/**
 * @file System/Kernel/Testing/Host/FileSystems/FileTreeTests.cpp
 * @brief Implements tests for the @ref Kernel::FileTree.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <string>

#include <FileSystems/ArchiveFileSystem.hpp>
#include <FileSystems/FileTree.hpp>
#include <Testing/Framework/Test.hpp>
#include <Testing/Host/FileSystems/ArchiveBuilder.hpp>
#include <Testing/Host/Threads/SchedulerMachine.hpp>

using namespace Kernel;
using namespace Kernel::Testing;

namespace {
  /**
   * @brief A file system with a few files, for mounting.
   */
  struct TestFiles {
      /**
       * @brief The archive with the files.
       */
      ArchiveBuilder Archive;

      /**
       * @brief The file system.
       */
      ArchiveFileSystem Files;

      /**
       * @brief Creates `File`, `Folder/File` and `Folder/Inner/`.
       * @param content The contents of both files.
       */
      explicit TestFiles(const std::string& content) {
        Archive.AddFile("File", content);
        Archive.AddFile("Folder/File", content);
        Archive.AddFolder("Folder/Inner/");
        Archive.Finish();

        Expect(
          Files.Load(Archive.Bytes.data(), Archive.Bytes.size()).HasValue()
        );
      }
  };

  /**
   * @brief Returns the start of a file, as text.
   * @param file The file.
   * @return Up to 16 characters.
   */
  std::string ReadStart(INode& file) {
    char bytes[16];

    return std::string(bytes, file.Read(0, bytes, 16).GetValue());
  }
}

TEST(FileTreeFindsPaths) {
  TestFiles files("content");
  FileTree tree;

  Expect(tree.Find("/").GetError() == Error::NotFound);
  Expect(tree.Open("/").GetError() == Error::NotFound);
  Expect(tree.Mount("/Folder", files.Files).GetError() == Error::NotFound);
  Assert(tree.Mount("/", files.Files).HasValue());

  INode* root = &files.Files.GetRoot();
  INode* folder = root->FindChild("Folder").GetValue();
  INode* file = folder->FindChild("File").GetValue();

  for (const char* path : {"", "/", "//"}) {
    Expect(tree.Find(path).GetValue() == root);
  }

  for (const char* path : {"/Folder/File", "Folder/File", "//Folder//File/"}) {
    Expect(tree.Find(path).GetValue() == file);
  }

  Expect(tree.Find(*folder, "File").GetValue() == file);
  Expect(tree.Find(*folder, "").GetValue() == folder);

  for (
    const char* path :
    {"/None", "/File/File", "/Folder/None/File", "/..", "/.", "/folder"}
  ) {
    Expect(tree.Find(path).GetError() == Error::NotFound);
  }

  // There is no way up from a folder.
  Expect(tree.Find(*folder, "../File").GetError() == Error::NotFound);
}

TEST(FileTreeMountsOverFolders) {
  TestFiles first("first");
  TestFiles second("second");
  TestFiles third("third");
  FileTree tree;

  Assert(tree.Mount("/", first.Files).HasValue());
  Assert(tree.Mount("/Folder/Inner", second.Files).HasValue());
  Assert(tree.Mount("/Folder/Inner/Folder", third.Files).HasValue());

  Expect(ReadStart(*tree.Find("/Folder/File").GetValue()) == "first");
  Expect(ReadStart(*tree.Find("/Folder/Inner/File").GetValue()) == "second");
  Expect(
    ReadStart(*tree.Find("/Folder/Inner/Folder/File").GetValue()) == "third"
  );

  Expect(tree.Mount("/", third.Files).GetError() == Error::AlreadyExists);
  Expect(
    tree.Mount("/Folder/Inner", third.Files).GetError() ==
    Error::AlreadyExists
  );
  Expect(
    tree.Mount("/File", third.Files).GetError() == Error::InvalidArgument
  );
  Expect(tree.Mount("/None", third.Files).GetError() == Error::NotFound);
}

TEST(FileTreeHasALimit) {
  ArchiveBuilder archive;
  ArchiveFileSystem root;
  ArchiveFileSystem empty;
  FileTree tree;

  for (Size index = 0; index < FileTree::MaximumFileSystems; ++index) {
    archive.AddFolder(std::to_string(index));
  }

  archive.Finish();

  Assert(root.Load(archive.Bytes.data(), archive.Bytes.size()).HasValue());
  Assert(tree.Mount("/", root).HasValue());

  for (Size index = 1; index < FileTree::MaximumFileSystems; ++index) {
    Expect(tree.Mount(std::to_string(index).c_str(), empty).HasValue());
  }

  Expect(tree.Mount("0", empty).GetError() == Error::OutOfMemory);
}

TEST(FileTreeOpensFilesWithAPositionEach) {
  SchedulerMachine machine(32 * MiB);
  TestFiles files("0123456789");
  FileTree tree;
  char bytes[8];

  machine.Boot();

  Assert(tree.Mount("/", files.Files).HasValue());

  Reference<KernelObject> first = tree.Open("/File").GetValue();
  Reference<KernelObject> second = tree.Open("/File").GetValue();

  Expect(first->Read(bytes, 8).GetValue() == 8);
  Expect(first->Read(bytes, 8).GetValue() == 2);
  Expect(std::string(bytes, 2) == "89");
  Expect(first->Read(bytes, 8).GetValue() == 0);
  Expect(second->Read(bytes, 4).GetValue() == 4);
  Expect(std::string(bytes, 4) == "0123");

  Expect(first->Write(bytes, 1).GetError() == Error::NotSupported);
  Expect(first->Open("File").GetError() == Error::NotSupported);
}

TEST(FileTreeOpensFromAFolder) {
  SchedulerMachine machine(32 * MiB);
  TestFiles files("content");
  TestFiles mounted("mounted");
  FileTree tree;
  char bytes[8];

  machine.Boot();

  Assert(tree.Mount("/", files.Files).HasValue());
  Assert(tree.Mount("/Folder/Inner", mounted.Files).HasValue());

  Reference<KernelObject> folder = tree.Open("/Folder").GetValue();
  Reference<KernelObject> file = folder->Open("Inner/File").GetValue();

  Expect(folder->Read(bytes, 8).GetError() == Error::NotSupported);
  Expect(folder->Open("../File").GetError() == Error::NotFound);
  Expect(folder->Open("None").GetError() == Error::NotFound);

  // The file stays open without the folder.
  folder = Reference<KernelObject>();

  Expect(file->Read(bytes, 8).GetValue() == 7);
  Expect(std::string(bytes, 7) == "mounted");
}
