/**
 * @file System/Kernel/Testing/Host/Processes/SystemCallTests.cpp
 * @brief Implements tests for the system calls.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <string>

#include <Console/ConsoleStream.hpp>
#include <FileSystems/ArchiveFileSystem.hpp>
#include <FileSystems/FileTree.hpp>
#include <Processes/SystemCalls.hpp>
#include <Testing/Framework/Test.hpp>
#include <Testing/Host/Console/ConsoleCapture.hpp>
#include <Testing/Host/FileSystems/ArchiveBuilder.hpp>
#include <Testing/Host/Processes/ProcessMachine.hpp>

using namespace Kernel;
using namespace Kernel::Testing;

namespace {
  /**
   * @brief An object that keeps what is written to it, up to a limit.
   */
  class RecordingObject final : public KernelObject {
    public:
      /**
       * @brief What was written.
       */
      std::string Text;

      /**
       * @brief The most characters it takes. Once it has them, writing fails.
       */
      Size Limit = ~Size(0);

      Result<Size> Write(const void* data, Size size) override {
        Size room = Limit - Text.size();
        Size count = size < room ? size : room;

        Text.append(static_cast<const char*>(data), count);

        return count == 0
          ? Result<Size>::Failure(Error::OutOfMemory)
          : Result<Size>::Success(count);
      }
  };

  /**
   * @brief An object without any operations.
   */
  class PlainObject final : public KernelObject {};

  /**
   * @brief The right to write.
   */
  constexpr HandleRights WriteRights {
    .Write = true
  };

  /**
   * @brief The right to read.
   */
  constexpr HandleRights ReadRights {
    .Read = true
  };

  /**
   * @brief A tree with one file, `Folder/File`, which is 1000 bytes long.
   */
  struct TestTree {
      /**
       * @brief The contents of the file.
       */
      std::string Content;

      /**
       * @brief The archive with the file.
       */
      ArchiveBuilder Archive;

      /**
       * @brief The file system.
       */
      ArchiveFileSystem Files;

      /**
       * @brief The tree.
       */
      FileTree Tree;

      /**
       * @brief Creates the file and mounts the file system.
       */
      TestTree() {
        for (int index = 0; index < 1000; ++index) {
          Content += static_cast<char>('a' + index % 26);
        }

        Archive.AddFile("Folder/File", Content);
        Archive.Finish();

        Expect(
          Files.Load(Archive.Bytes.data(), Archive.Bytes.size()).HasValue()
        );
        Expect(Tree.Mount("/", Files).HasValue());
      }

      /**
       * @brief Gives a process a handle to the start of the tree.
       * @param process The process.
       * @param rights The rights of the handle.
       * @return The handle.
       */
      Handle AddTo(Process& process, HandleRights rights) {
        Reference<KernelObject> folder = Tree.Open("/").GetValue();

        return process.GetHandles().Add(*folder.Get(), rights).GetValue();
      }
  };

  /**
   * @brief Makes a system call as the calling program.
   * @param call The request.
   * @param first The first argument.
   * @param second The second argument.
   * @param third The third argument.
   * @return The result.
   */
  Result<UIntPtr> Call(
    SystemCall call,
    UIntPtr first = 0,
    UIntPtr second = 0,
    UIntPtr third = 0
  ) {
    return HandleSystemCall(
      *Process::GetCurrent(),
      {
        .Number = static_cast<UInt32>(call),
        .Arguments = {first, second, third}
      }
    );
  }
}

TEST(SystemCallExitEndsTheProgram) {
  ProcessMachine machine;
  Process process("Test");

  machine.Run(
    process,
    {},
    [&](VirtualAddress, VirtualAddress, UInt32, UInt32) {
      static_cast<void>(Call(SystemCall::Exit, 5));

      Expect(false);
    }
  );

  Expect(process.GetState() == ProcessState::Exited);
  Expect(process.GetExitCode() == 5);
}

TEST(SystemCallWriteReachesTheConsole) {
  CapturingSink& capture = GetCapture();
  ProcessMachine machine;
  Process process("Test");
  Handle console =
    process.GetHandles().Add(KernelConsoleStream, WriteRights).GetValue();

  machine.Run(
    process,
    {console},
    [&](VirtualAddress, VirtualAddress stackTop, UInt32 argument, UInt32) {
      VirtualAddress text = stackTop - 16;

      // A percent sign must not be taken for a format.
      __builtin_memcpy(text.ToPointer<char>(), "100%s\n", 6);

      Expect(
        Call(SystemCall::Write, argument, text.GetValue(), 6).GetValue() == 6
      );

      Process::GetCurrent()->Exit(0);
    }
  );

  Expect(capture.Take() == "100%s\n");
}

TEST(SystemCallWriteHandlesAnySize) {
  ProcessMachine machine;
  RecordingObject object;
  Process process("Test");
  Handle handle = process.GetHandles().Add(object, WriteRights).GetValue();
  constexpr Size Length = 10'000;

  machine.Run(
    process,
    {handle},
    [&](VirtualAddress, VirtualAddress stackTop, UInt32 argument, UInt32) {
      // It crosses pages, and does not start or end at the end of one.
      VirtualAddress text = stackTop - Length - 123;

      for (Size index = 0; index < Length; ++index) {
        text.ToPointer<char>()[index] = static_cast<char>('a' + index % 26);
      }

      UIntPtr address = text.GetValue();

      Expect(
        Call(SystemCall::Write, argument, address, Length).GetValue() == Length
      );
      Expect(Call(SystemCall::Write, argument, address, 0).GetValue() == 0);

      Process::GetCurrent()->Exit(0);
    }
  );

  Assert(object.Text.size() == Length);

  bool isRight = true;

  for (Size index = 0; index < Length; ++index) {
    isRight = isRight && object.Text[index] == static_cast<char>(
      'a' + index % 26
    );
  }

  Expect(isRight);
}

TEST(SystemCallWriteStopsWhenTheObjectIsFull) {
  ProcessMachine machine;
  RecordingObject object;
  Process process("Test");
  Handle handle = process.GetHandles().Add(object, WriteRights).GetValue();

  object.Limit = 300;

  machine.Run(
    process,
    {handle},
    [&](VirtualAddress, VirtualAddress stackTop, UInt32 argument, UInt32) {
      UIntPtr address = (stackTop - 1024).GetValue();

      Expect(
        Call(SystemCall::Write, argument, address, 1024).GetValue() == 300
      );
      Expect(
        Call(SystemCall::Write, argument, address, 1024).GetError() ==
        Error::OutOfMemory
      );

      Process::GetCurrent()->Exit(0);
    }
  );
}

TEST(SystemCallsRejectAddressesThatAreNotTheProgramsOwn) {
  ProcessMachine machine;
  RecordingObject object;
  Process process("Test");
  Handle handle = process.GetHandles().Add(object, WriteRights).GetValue();
  void* kernelMemory = machine.Memory.Space.Allocate(PageSize);

  machine.Run(
    process,
    {handle},
    [&](VirtualAddress, VirtualAddress stackTop, UInt32 argument, UInt32) {
      UIntPtr top = stackTop.GetValue();
      UIntPtr kernel = VirtualAddress::FromPointer(kernelMemory).GetValue();
      UIntPtr wrong[][2] = {
        {0, 1},
        {top, 1},
        {top - 10, 11},
        {top - 10, ~UIntPtr(0)},
        {top - Process::StackSize - 1, 1},
        {kernel, 4},
        {~UIntPtr(0), 1}
      };

      for (const auto& [address, size] : wrong) {
        Expect(
          Call(SystemCall::Write, argument, address, size).GetError() ==
          Error::InvalidArgument
        );
      }

      Process::GetCurrent()->Exit(0);
    }
  );

  Expect(object.Text.empty());

  machine.Memory.Space.Free(kernelMemory);
}

TEST(SystemCallsCheckHandlesAndRights) {
  ProcessMachine machine;
  RecordingObject object;
  PlainObject plain;
  Process process("Test");
  HandleTable& handles = process.GetHandles();
  UIntPtr weak = static_cast<UIntPtr>(handles.Add(object, {}).GetValue());
  UIntPtr strong =
    static_cast<UIntPtr>(handles.Add(object, WriteRights).GetValue());
  UIntPtr useless =
    static_cast<UIntPtr>(handles.Add(plain, WriteRights).GetValue());

  machine.Run(
    process,
    {},
    [&](VirtualAddress, VirtualAddress stackTop, UInt32, UInt32) {
      UIntPtr text = (stackTop - 16).GetValue();

      Expect(
        Call(SystemCall::Write, weak, text, 1).GetError() ==
        Error::AccessDenied
      );
      Expect(
        Call(SystemCall::Write, useless, text, 1).GetError() ==
        Error::NotSupported
      );
      Expect(
        Call(SystemCall::Write, 0, text, 1).GetError() == Error::NotFound
      );
      Expect(Call(SystemCall::Write, strong, text, 1).GetValue() == 1);
      Expect(Call(SystemCall::CloseHandle, strong).HasValue());
      Expect(
        Call(SystemCall::Write, strong, text, 1).GetError() == Error::NotFound
      );
      Expect(
        Call(SystemCall::CloseHandle, strong).GetError() == Error::NotFound
      );

      Process::GetCurrent()->Exit(0);
    }
  );

  Expect(object.Text.size() == 1);
}

TEST(SystemCallsOpenAndReadAFile) {
  ProcessMachine machine;
  TestTree files;
  Process process("Test");
  Handle folder = files.AddTo(process, ReadRights);

  machine.Run(
    process,
    {Handle::None, folder},
    [&](VirtualAddress, VirtualAddress stackTop, UInt32, UInt32 argument) {
      char* path = (stackTop - 16).ToPointer<char>();
      VirtualAddress buffer = stackTop - 2048;
      UIntPtr address = buffer.GetValue();

      __builtin_memcpy(path, "Folder/File", 11);

      UIntPtr file = Call(
        SystemCall::Open,
        argument,
        VirtualAddress::FromPointer(path).GetValue(),
        11
      ).GetValue();

      // More than the kernel copies at once, then the rest, then nothing.
      Expect(Call(SystemCall::Read, file, address, 600).GetValue() == 600);
      Expect(
        Call(SystemCall::Read, file, address + 600, 1000).GetValue() == 400
      );
      Expect(Call(SystemCall::Read, file, address, 1000).GetValue() == 0);

      for (Size index = 0; index < files.Content.size(); ++index) {
        Expect(buffer.ToPointer<char>()[index] == files.Content[index]);
      }

      // The file's handle can do no more than the folder's.
      Expect(
        Call(SystemCall::Write, file, address, 1).GetError() ==
        Error::AccessDenied
      );
      Expect(Call(SystemCall::CloseHandle, file).HasValue());
      Expect(
        Call(SystemCall::Read, file, address, 1).GetError() == Error::NotFound
      );

      Process::GetCurrent()->Exit(0);
    }
  );
}

TEST(SystemCallReadLosesNothingToAWrongAddress) {
  ProcessMachine machine;
  TestTree files;
  Process process("Test");
  Reference<KernelObject> file = files.Tree.Open("Folder/File").GetValue();
  Handle handle =
    process.GetHandles().Add(*file.Get(), ReadRights).GetValue();
  void* kernelMemory = machine.Memory.Space.Allocate(PageSize);

  machine.Run(
    process,
    {handle},
    [&](
      VirtualAddress entry,
      VirtualAddress stackTop,
      UInt32 argument,
      UInt32
    ) {
      UIntPtr top = stackTop.GetValue();
      UIntPtr kernel = VirtualAddress::FromPointer(kernelMemory).GetValue();

      // The program's own code is among them, since it is read-only.
      for (UIntPtr address : {UIntPtr(0), top - 9, kernel, entry.GetValue()}) {
        Expect(
          Call(SystemCall::Read, argument, address, 10).GetError() ==
          Error::InvalidArgument
        );
      }

      Expect(Call(SystemCall::Read, argument, top - 10, 0).GetValue() == 0);
      Expect(Call(SystemCall::Read, argument, top - 10, 10).GetValue() == 10);
      Expect((stackTop - 10).ToPointer<char>()[0] == 'a');

      Process::GetCurrent()->Exit(0);
    }
  );

  machine.Memory.Space.Free(kernelMemory);
}

TEST(SystemCallOpenChecksWhatItIsGiven) {
  ProcessMachine machine;
  TestTree files;
  PlainObject plain;
  Process process("Test");
  UIntPtr weak = static_cast<UIntPtr>(files.AddTo(process, WriteRights));
  UIntPtr useless = static_cast<UIntPtr>(
    process.GetHandles().Add(plain, ReadRights).GetValue()
  );

  machine.Run(
    process,
    {Handle::None, files.AddTo(process, ReadRights)},
    [&](VirtualAddress, VirtualAddress stackTop, UInt32, UInt32 argument) {
      UIntPtr path = (stackTop - 512).GetValue();
      UIntPtr top = stackTop.GetValue();

      __builtin_memset((stackTop - 512).ToPointer<char>(), '/', 512);

      Expect(
        Call(SystemCall::Open, weak, path, 1).GetError() == Error::AccessDenied
      );
      Expect(
        Call(SystemCall::Open, useless, path, 1).GetError() ==
        Error::NotSupported
      );
      Expect(Call(SystemCall::Open, 0, path, 1).GetError() == Error::NotFound);
      Expect(
        Call(SystemCall::Open, argument, path, 256).GetError() ==
        Error::InvalidArgument
      );
      Expect(
        Call(SystemCall::Open, argument, top - 1, 2).GetError() ==
        Error::InvalidArgument
      );
      Expect(
        Call(SystemCall::Open, argument, path, 255).HasValue()
      );

      // Until there is no room for another handle.
      Size count = 0;

      while (Call(SystemCall::Open, argument, path, 1).HasValue()) {
        ++count;
      }

      Expect(count == HandleTable::Capacity - 4);
      Expect(
        Call(SystemCall::Open, argument, path, 1).GetError() ==
        Error::OutOfMemory
      );

      Process::GetCurrent()->Exit(0);
    }
  );
}

TEST(SystemCallsRejectUnknownNumbers) {
  ProcessMachine machine;
  Process process("Test");

  for (UInt32 number : {0u, 6u, 1000u, ~0u}) {
    Expect(
      HandleSystemCall(
        process,
        {
          .Number = number
        }
      ).GetError() == Error::NotImplemented
    );
  }
}
