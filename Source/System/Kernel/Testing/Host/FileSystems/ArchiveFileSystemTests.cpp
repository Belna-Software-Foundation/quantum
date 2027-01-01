/**
 * @file System/Kernel/Testing/Host/FileSystems/ArchiveFileSystemTests.cpp
 * @brief Implements tests for the @ref Kernel::ArchiveFileSystem.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <string>
#include <vector>

#include <FileSystems/ArchiveFileSystem.hpp>
#include <Testing/Framework/Test.hpp>
#include <Testing/Host/FileSystems/ArchiveBuilder.hpp>

using namespace Kernel;
using namespace Kernel::Testing;

namespace {
  /**
   * @brief Reads a whole file, a few bytes at a time.
   * @param file The file.
   * @return Its contents.
   */
  std::string ReadAll(INode& file) {
    std::string content;
    char bytes[7];
    Size count = 1;

    while (count > 0) {
      count = file.Read(content.size(), bytes, sizeof(bytes)).GetValue();
      content.append(bytes, count);
    }

    return content;
  }

  /**
   * @brief Loads an archive that must not be accepted.
   * @param bytes The archive.
   * @return The error.
   */
  Error GetLoadError(const std::vector<UInt8>& bytes) {
    ArchiveFileSystem files;

    return files.Load(bytes.data(), bytes.size()).GetError();
  }
}

TEST(ArchiveFileSystemHasFilesAndFolders) {
  for (bool isGNU : {false, true}) {
    ArchiveBuilder archive;
    ArchiveFileSystem files;

    archive.IsGNU = isGNU;

    archive.AddFolder("./");
    archive.AddFile("./First.txt", "first");
    archive.AddFolder("./Folder/");
    archive.AddFile("./Folder/Second.txt", std::string(512, 'x'));
    archive.AddFile("./Folder/Empty", "");
    archive.Finish();

    Assert(files.Load(archive.Bytes.data(), archive.Bytes.size()).HasValue());

    INode& root = files.GetRoot();
    INode* first = root.FindChild("First.txt").GetValue();
    INode* folder = root.FindChild("Folder").GetValue();
    INode* second = folder->FindChild("Second.txt").GetValue();
    INode* empty = folder->FindChild("Empty").GetValue();

    Expect(files.GetFileCount() == 3);
    Expect(root.GetType() == NodeType::Folder);
    Expect(root.GetName().IsEmpty());
    Expect(first->GetType() == NodeType::File);
    Expect(first->GetName() == "First.txt");
    Expect(first->GetSize() == 5);
    Expect(ReadAll(*first) == "first");
    Expect(folder->GetType() == NodeType::Folder);
    Expect(folder->GetSize() == 0);
    Expect(ReadAll(*second) == std::string(512, 'x'));
    Expect(ReadAll(*empty).empty());

    Expect(root.GetChild(0).GetValue() == first);
    Expect(root.GetChild(1).GetValue() == folder);
    Expect(root.GetChild(2).GetError() == Error::NotFound);
    Expect(root.FindChild("first.txt").GetError() == Error::NotFound);
    Expect(root.FindChild("First").GetError() == Error::NotFound);
    Expect(first->FindChild("First.txt").GetError() == Error::NotFound);
    Expect(first->GetChild(0).GetError() == Error::NotFound);
  }
}

TEST(ArchiveFileSystemReadsPartsOfAFile) {
  ArchiveBuilder archive;
  ArchiveFileSystem files;
  char bytes[8] = "-------";

  archive.AddFile("File", "0123456789");
  archive.Finish();

  Assert(files.Load(archive.Bytes.data(), archive.Bytes.size()).HasValue());

  INode* file = files.GetRoot().FindChild("File").GetValue();

  Expect(file->Read(8, bytes, 4).GetValue() == 2);
  Expect(std::string(bytes) == "89-----");
  Expect(file->Read(10, bytes, 4).GetValue() == 0);
  Expect(file->Read(~UInt64(0), bytes, 4).GetValue() == 0);
  Expect(file->Read(0x1'0000'0000, bytes, 4).GetValue() == 0);
  Expect(
    files.GetRoot().Read(0, bytes, 4).GetError() == Error::NotSupported
  );
}

TEST(ArchiveFileSystemAddsMissingFolders) {
  ArchiveBuilder archive;
  ArchiveFileSystem files;

  archive.AddFile("c/File", "content", "a/b");
  archive.AddFolder("a//b/");
  archive.Finish();

  Assert(files.Load(archive.Bytes.data(), archive.Bytes.size()).HasValue());

  INode* node = &files.GetRoot();

  for (const char* name : {"a", "b", "c", "File"}) {
    Result<INode*> child = node->FindChild(name);

    Assert(child.HasValue());

    node = child.GetValue();
  }

  Expect(ReadAll(*node) == "content");
  Expect(files.GetFileCount() == 1);
  Expect(files.GetRoot().GetChild(1).GetError() == Error::NotFound);
}

TEST(ArchiveFileSystemTakesTheLastOfTwoFiles) {
  ArchiveBuilder archive;
  ArchiveFileSystem files;

  archive.AddFile("File", "old");
  archive.AddFile("File", "newer");
  archive.Finish();

  Assert(files.Load(archive.Bytes.data(), archive.Bytes.size()).HasValue());

  Expect(files.GetFileCount() == 1);
  Expect(ReadAll(*files.GetRoot().FindChild("File").GetValue()) == "newer");
}

TEST(ArchiveFileSystemUsesTheWholeNameField) {
  ArchiveBuilder archive;
  ArchiveFileSystem files;
  std::string name(100, 'n');

  archive.AddFile(name, "content");
  archive.Finish();

  Assert(files.Load(archive.Bytes.data(), archive.Bytes.size()).HasValue());

  Expect(
    files.GetRoot().FindChild(StringView(name.data(), 100)).HasValue()
  );
}

TEST(ArchiveFileSystemCanBeEmpty) {
  ArchiveFileSystem files;
  UInt8 zeros[1024] = {};

  Expect(files.Load(zeros, 0).HasValue());
  Expect(files.Load(zeros, sizeof(zeros)).HasValue());
  Expect(files.GetRoot().GetChild(0).GetError() == Error::NotFound);
}

TEST(ArchiveFileSystemRejectsDamage) {
  ArchiveBuilder archive;

  archive.AddFile("File", "content");

  std::vector<UInt8> good = archive.Bytes;

  // Every byte of a header counts for its checksum.
  for (Size index = 0; index < 512; ++index) {
    std::vector<UInt8> bytes = good;

    bytes[index] ^= 1;

    ArchiveFileSystem files;
    Result<void> loaded = files.Load(bytes.data(), bytes.size());

    // The space after the checksum is the only byte that says nothing.
    Expect(loaded.HasError() || index == 155);
  }

  // The contents are cut off.
  good.resize(512 + 6);

  Expect(GetLoadError(good) == Error::InvalidArgument);

  good.resize(512);

  Expect(GetLoadError(good) == Error::InvalidArgument);
}

TEST(ArchiveFileSystemReadsAFileThatEndsTheArchive) {
  ArchiveBuilder archive;
  ArchiveFileSystem files;

  archive.AddFile("File", "content");
  archive.Bytes.resize(512 + 7);

  Assert(files.Load(archive.Bytes.data(), archive.Bytes.size()).HasValue());

  Expect(ReadAll(*files.GetRoot().FindChild("File").GetValue()) == "content");
}

TEST(ArchiveFileSystemRejectsWrongSizes) {
  // Not octal, negative as GNU `tar` writes it, and larger than the archive.
  for (const char* size : {"0000000000x", "\xff\xff\xff\xff", "77777777777"}) {
    ArchiveBuilder archive;

    archive.AddFile("File", "content");

    std::memcpy(
      archive.Bytes.data() + ArchiveBuilder::SizeOffset,
      size,
      std::strlen(size)
    );
    archive.UpdateChecksum();
    archive.Finish();

    Expect(GetLoadError(archive.Bytes) == Error::InvalidArgument);
  }
}

TEST(ArchiveFileSystemRejectsPathsItCannotHave) {
  std::string deep;

  for (int depth = 0; depth < 33; ++depth) {
    deep += "d/";
  }

  for (const std::string& path : {std::string("../File"), deep}) {
    ArchiveBuilder archive;

    archive.AddFile(path, "content");
    archive.Finish();

    Expect(GetLoadError(archive.Bytes) == Error::InvalidArgument);
  }

  // A file can't be a folder too, nor the root.
  ArchiveBuilder inside;
  ArchiveBuilder replaced;
  ArchiveBuilder nameless;

  inside.AddFile("File", "content");
  inside.AddFile("File/Other", "content");
  replaced.AddFolder("Node/");
  replaced.AddFile("Node", "content");
  nameless.AddFile("./", "content");

  Expect(GetLoadError(inside.Bytes) == Error::InvalidArgument);
  Expect(GetLoadError(replaced.Bytes) == Error::InvalidArgument);
  Expect(GetLoadError(nameless.Bytes) == Error::InvalidArgument);
}

TEST(ArchiveFileSystemRejectsLinks) {
  ArchiveBuilder archive;

  archive.AddHeader("Link", "", '2', 0);
  archive.Finish();

  Expect(GetLoadError(archive.Bytes) == Error::NotSupported);
}
