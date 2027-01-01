/**
 * @file System/Kernel/Testing/Host/Processes/ELFImageTests.cpp
 * @brief Implements tests for the @ref Kernel::ELFImage.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <random>
#include <vector>

#include <Memory/UserAddressSpace.hpp>
#include <Processes/ELFImage.hpp>
#include <Testing/Framework/Test.hpp>
#include <Testing/Host/FileSystems/MemoryFile.hpp>
#include <Testing/Host/Processes/ProgramBuilder.hpp>
#include <Testing/Host/Threads/SchedulerMachine.hpp>

using namespace Kernel;
using namespace Kernel::Testing;

namespace {
  /**
   * @brief Creates some bytes that are not all the same.
   * @param size The number of bytes.
   * @param seed What the first one is.
   * @return The bytes.
   */
  std::vector<UInt8> MakeBytes(Size size, UInt8 seed) {
    std::vector<UInt8> bytes(size);

    for (Size index = 0; index < size; ++index) {
      bytes[index] = static_cast<UInt8>(seed + index * 7);
    }

    return bytes;
  }

  /**
   * @brief Describes a program with constant data, code, and data with zeros
   *        after it.
   * @return The builder.
   */
  ProgramBuilder MakeProgram() {
    ProgramBuilder program;

    program.Segments = {
      {0, MakeBytes(300, 1), 300, 4},
      {0x1010, MakeBytes(5000, 2), 5000, 5},
      {0x4100, MakeBytes(100, 3), 9000, 6}
    };
    program.EntryPoint = 0x1020;

    return program;
  }

  /**
   * @brief Reads the headers of a file.
   * @param bytes The file.
   * @return Success or the error.
   */
  Result<void> ReadHeaders(const std::vector<UInt8>& bytes) {
    MemoryFile file(bytes);
    ELFImage image(file);

    return image.ReadHeaders();
  }

  /**
   * @brief A machine with an address space to load programs into.
   */
  struct LoadingMachine : SchedulerMachine {
      /**
       * @brief The address space.
       */
      UserAddressSpace Space;

      /**
       * @brief Creates both. Half of the memory is HighMem.
       */
      LoadingMachine() : SchedulerMachine(32 * MiB) {
        Boot();

        Expect(Space.Initialize(Memory.Space, Memory.Cache).HasValue());
      }
  };
}

TEST(ELFImageLoadsEverySegment) {
  LoadingMachine machine;
  ProgramBuilder program = MakeProgram();
  MemoryFile file(program.Build());
  ELFImage image(file);

  Assert(image.ReadHeaders().HasValue());

  Result<VirtualAddress> entry = image.LoadInto(machine.Space);

  Assert(entry.HasValue());

  VirtualAddress start = entry.GetValue() - program.EntryPoint;

  Expect(start.IsAligned(PageSize));

  for (const ProgramBuilder::Segment& segment : program.Segments) {
    std::vector<UInt8> expected = segment.Content;
    std::vector<UInt8> found(segment.MemorySize, 0xFF);

    expected.resize(segment.MemorySize, 0);

    Expect(
      machine.Space.CopyFrom(
        start + segment.Address,
        found.data(),
        found.size()
      ).HasValue()
    );
    Expect(found == expected);

    // Only the last one is for writing, to its very end.
    Expect(
      machine.Space.CanWrite(start + segment.Address, segment.MemorySize) ==
      (segment.Flags == 6)
    );
  }

  machine.Space.Verify();
}

TEST(ELFImageKeepsDistancesFromALaterStart) {
  LoadingMachine machine;
  ProgramBuilder program;

  // The addresses need not start at 0, nor segments follow each other.
  program.Segments = {
    {0x0804'8000, MakeBytes(10, 1), 10, 5},
    {0x0805'0008, MakeBytes(10, 2), 10, 6}
  };
  program.EntryPoint = 0x0804'8004;

  MemoryFile file(program.Build());
  ELFImage image(file);

  Assert(image.ReadHeaders().HasValue());

  VirtualAddress entry = image.LoadInto(machine.Space).GetValue();
  UInt8 byte = 0;

  Expect(machine.Space.CopyFrom(entry, &byte, 1).HasValue());
  Expect(byte == program.Segments[0].Content[4]);
  Expect(machine.Space.CopyFrom(entry + 0x8004, &byte, 1).HasValue());
  Expect(byte == program.Segments[1].Content[0]);
}

TEST(ELFImageSkipsOtherEntries) {
  ProgramBuilder program = MakeProgram();

  // Notes for tools, and a segment without any memory.
  program.Segments.insert(program.Segments.begin(), {0x9000, {}, 50, 4, 4});
  program.Segments.push_back({0, {}, 0, 6, 1});

  Expect(ReadHeaders(program.Build()).HasValue());
}

TEST(ELFImageRejectsWhatIsNoProgram) {
  std::vector<UInt8> good = MakeProgram().Build();
  std::vector<UInt8> text = MakeBytes(1000, 'a');
  std::vector<UInt8> withoutSegments = ProgramBuilder().Build();

  Expect(ReadHeaders({}).GetError() == Error::InvalidArgument);
  Expect(ReadHeaders(text).GetError() == Error::InvalidArgument);
  Expect(ReadHeaders(withoutSegments).GetError() == Error::InvalidArgument);

  // The file ends in the header, and then in the list of segments.
  for (Size size : {Size(51), ProgramBuilder::HeaderSize + 40}) {
    std::vector<UInt8> cut(good.begin(), good.begin() + size);

    Expect(ReadHeaders(cut).GetError() == Error::InvalidArgument);
  }
}

TEST(ELFImageRejectsProgramsThatCannotRunHere) {
  struct Change {
      Size Offset;
      UInt32 Value;
      Size Bytes;
  };

  // 64-bit, big-endian, an unknown version, a fixed address, another
  // processor, and entries of another size.
  constexpr Change changes[] = {
    {4, 2, 1},
    {5, 2, 1},
    {6, 2, 1},
    {16, 2, 2},
    {18, 62, 2},
    {42, 56, 2}
  };

  for (const Change& change : changes) {
    std::vector<UInt8> bytes = MakeProgram().Build();

    ProgramBuilder::Put(bytes, change.Offset, change.Value, change.Bytes);

    Expect(ReadHeaders(bytes).GetError() == Error::NotSupported);
  }

  // An interpreter, and data for each thread.
  for (UInt32 type : {3u, 7u}) {
    ProgramBuilder program = MakeProgram();

    program.Segments.push_back({0, {}, 10, 4, type});

    Expect(ReadHeaders(program.Build()).GetError() == Error::NotSupported);
  }
}

TEST(ELFImageRejectsWrongSegments) {
  using Segment = ProgramBuilder::Segment;

  const std::vector<Segment> wrong[] = {
    // More in the file than in memory.
    {{0, MakeBytes(10, 1), 9}},
    // Past the end of all addresses.
    {{0xFFFF'F000, {}, 0x1001}},
    {{0x1000, {}, 0xFFFF'FFFF}},
    // Out of order, over each other, and on the same page.
    {{0x2000, {}, 10}, {0x1000, {}, 10}},
    {{0x1000, {}, 0x1001}, {0x2000, {}, 10}},
    {{0x1000, {}, 10}, {0x1800, {}, 10}},
    // Too many.
    std::vector<Segment>()
  };

  for (const std::vector<Segment>& segments : wrong) {
    ProgramBuilder program;

    program.Segments = segments;

    for (UInt32 index = 0; segments.empty() && index < 17; ++index) {
      program.Segments.push_back({index * 0x1000, {}, 10});
    }

    Expect(ReadHeaders(program.Build()).GetError() == Error::InvalidArgument);
  }
}

TEST(ELFImageFailsCleanlyWhileLoading) {
  LoadingMachine machine;
  std::vector<UInt8> cut = MakeProgram().Build();
  ProgramBuilder large;

  cut.pop_back();
  large.Segments = {{0, {}, 0xFFFF'0000}};

  MemoryFile cutFile(cut);
  MemoryFile largeFile(large.Build());
  ELFImage cutImage(cutFile);
  ELFImage largeImage(largeFile);
  ELFImage unread(cutFile);

  Assert(cutImage.ReadHeaders().HasValue());
  Assert(largeImage.ReadHeaders().HasValue());

  Expect(
    cutImage.LoadInto(machine.Space).GetError() == Error::InvalidArgument
  );
  Expect(largeImage.LoadInto(machine.Space).GetError() == Error::OutOfMemory);
  Expect(unread.LoadInto(machine.Space).GetError() == Error::InvalidArgument);
}

TEST(ELFImageSurvivesDamagedFiles) {
  SchedulerMachine machine(32 * MiB);

  machine.Boot();

  std::vector<UInt8> good = MakeProgram().Build();
  std::mt19937 random(1);
  Size headerBytes =
    ProgramBuilder::HeaderSize + 3 * ProgramBuilder::EntrySize;
  Size freeBefore = machine.Memory.FreePages();
  Size loadedCount = 0;

  for (int round = 0; round < 3000; ++round) {
    std::vector<UInt8> bytes = good;
    Size changes = 1 + random() % 3;

    for (Size change = 0; change < changes; ++change) {
      bytes[random() % headerBytes] = static_cast<UInt8>(random());
    }

    // Whatever happens, it must be an error or a program, and no memory may
    // be lost.
    MemoryFile file(bytes);
    ELFImage image(file);
    UserAddressSpace space;

    Expect(
      space.Initialize(machine.Memory.Space, machine.Memory.Cache).HasValue()
    );

    if (image.ReadHeaders().HasValue() && image.LoadInto(space).HasValue()) {
      ++loadedCount;
    }
  }

  Expect(loadedCount > 0);
  Expect(machine.Memory.FreePages() == freeBefore);

  machine.Memory.Verify();
}
