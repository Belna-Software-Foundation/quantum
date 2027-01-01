# Host tests: the kernel's memory management code built for Linux with the
# host compiler and sanitizers, linked against fakes for the hardware seams.
# A separate project from the kernel's, since it needs the host compiler, not
# the cross toolchain. Scripts/Test.sh configures one build per configuration.

cmake_minimum_required(VERSION 3.28)
project(QuantumTests LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

set(HostBits 64 CACHE STRING "Host word size to build for: 32 or 64.")
set(Sanitizers "address,undefined" CACHE STRING "-fsanitize= list, or empty.")

cmake_path(SET KernelDirectory NORMALIZE ${CMAKE_CURRENT_SOURCE_DIR}/..)
list(APPEND CMAKE_MODULE_PATH ${KernelDirectory}/CMake)

# The memory code is built as for the i586 kernel, only hosted.
set(Architecture i586)

add_library(HostOptions INTERFACE)
# Tests use the kernel's include roots: <Testing/Framework/Test.hpp> and, from
# Lib/, <Types.hpp>.
target_include_directories(
  HostOptions INTERFACE
  ${KernelDirectory}
  ${KernelDirectory}/Lib
)
target_compile_definitions(
  HostOptions INTERFACE
  QUANTUM_ARCH_X86
  QUANTUM_ARCH_I586
  QUANTUM_DEBUG  # The tests exercise the debug-build checks.
)
target_compile_options(
  HostOptions INTERFACE
  -m${HostBits}
  -O1
  -g
  -fno-omit-frame-pointer
  -Wall
  -Wextra
)
target_link_options(HostOptions INTERFACE -m${HostBits})

if(Sanitizers)
  target_compile_options(
    HostOptions INTERFACE
    -fsanitize=${Sanitizers}
    -fno-sanitize-recover=all
  )
  target_link_options(HostOptions INTERFACE -fsanitize=${Sanitizers})
endif()

# Stand-ins for the hardware seams, swapped in at link time.
add_library(
  HostFakes STATIC
  Host/Fakes/CPU.cpp
  Host/Fakes/CurrentCPU.cpp
  Host/Fakes/InterruptController.cpp
  Host/Fakes/KeyboardController.cpp
  Host/Fakes/PageTable.cpp
  Host/Fakes/Panic.cpp
  Host/Fakes/PhysicalMemory.cpp
  Host/Fakes/Spinlock.cpp
  Host/Fakes/ThreadContext.cpp
  Host/Fakes/Timer.cpp
  Host/Fakes/UserMode.cpp
)
target_link_libraries(HostFakes PUBLIC HostOptions)

include(KernelMemorySources)
list(TRANSFORM KernelMemorySources PREPEND ${KernelDirectory}/)

add_library(KernelMemory STATIC ${KernelMemorySources})
target_link_libraries(KernelMemory PUBLIC HostOptions HostFakes)

# Boot information parsing is portable and reaches no hardware.
add_library(
  KernelBoot STATIC
  ${KernelDirectory}/Boot/Multiboot2Information.cpp
)
target_link_libraries(KernelBoot PUBLIC HostOptions HostFakes)

# The console, the formatter, interrupt dispatch, threads, processes, files
# and the clock reach hardware only through the fakes.
add_library(
  KernelCore STATIC
  ${KernelDirectory}/Arch/x86/Console/TextScreen.cpp
  ${KernelDirectory}/Console/Console.cpp
  ${KernelDirectory}/Console/ConsoleStream.cpp
  ${KernelDirectory}/Console/Formatter.cpp
  ${KernelDirectory}/Console/OutputBuffer.cpp
  ${KernelDirectory}/FileSystems/ArchiveFileSystem.cpp
  ${KernelDirectory}/FileSystems/FileTree.cpp
  ${KernelDirectory}/FileSystems/OpenFile.cpp
  ${KernelDirectory}/FileSystems/OpenFolder.cpp
  ${KernelDirectory}/Input/Key.cpp
  ${KernelDirectory}/Input/Keyboard.cpp
  ${KernelDirectory}/Input/KeyboardEcho.cpp
  ${KernelDirectory}/Input/KeyboardLayout.cpp
  ${KernelDirectory}/Input/ScanCodeDecoder.cpp
  ${KernelDirectory}/Interrupts/InterruptDispatcher.cpp
  ${KernelDirectory}/Processes/ELFImage.cpp
  ${KernelDirectory}/Processes/HandleTable.cpp
  ${KernelDirectory}/Processes/KernelObject.cpp
  ${KernelDirectory}/Processes/Process.cpp
  ${KernelDirectory}/Processes/SystemCalls.cpp
  ${KernelDirectory}/Sync/Mutex.cpp
  ${KernelDirectory}/Sync/Semaphore.cpp
  ${KernelDirectory}/Threads/KernelStack.cpp
  ${KernelDirectory}/Threads/Scheduler.cpp
  ${KernelDirectory}/Threads/Thread.cpp
  ${KernelDirectory}/Threads/WaitQueue.cpp
  ${KernelDirectory}/Time/Clock.cpp
)
target_link_libraries(KernelCore PUBLIC HostOptions HostFakes KernelMemory)

add_library(TestFramework STATIC Framework/TestRunner.cpp)
target_link_libraries(TestFramework PUBLIC HostOptions)

# Tests are compiled into the executable, not a library: nothing references
# them by name, so an archive would leave them out.
add_executable(
  HostTests
  Host/Main.cpp
  Host/Arch/CurrentCPUTests.cpp
  Host/Arch/PhysicalMemoryTests.cpp
  Host/Arch/TextScreenTests.cpp
  Host/Boot/Multiboot2InformationTests.cpp
  Host/Console/ConsoleTests.cpp
  Host/Console/FormatterTests.cpp
  Host/Console/OutputBufferTests.cpp
  Host/CPU/CPULocalTests.cpp
  Host/FileSystems/ArchiveFileSystemTests.cpp
  Host/FileSystems/FileTreeTests.cpp
  Host/Framework/TestFrameworkTests.cpp
  Host/Input/KeyboardEchoTests.cpp
  Host/Input/KeyboardLayoutTests.cpp
  Host/Input/KeyboardTests.cpp
  Host/Input/ScanCodeDecoderTests.cpp
  Host/Interrupts/InterruptDispatcherTests.cpp
  Host/Lib/BalancedTreeTests.cpp
  Host/Lib/BitmapTests.cpp
  Host/Lib/LinkedListTests.cpp
  Host/Lib/LinkedStackTests.cpp
  Host/Lib/ReferenceTests.cpp
  Host/Lib/RingBufferTests.cpp
  Host/Lib/StringViewTests.cpp
  Host/Memory/HeapTests.cpp
  Host/Memory/KernelAddressSpaceTests.cpp
  Host/Memory/PageAllocatorInitializationTests.cpp
  Host/Memory/PageAllocatorStressTests.cpp
  Host/Memory/PageAllocatorTests.cpp
  Host/Memory/PageCacheTests.cpp
  Host/Memory/PageFrameDatabaseTests.cpp
  Host/Memory/SlabCacheTests.cpp
  Host/Memory/TypesTests.cpp
  Host/Memory/UserAddressSpaceTests.cpp
  Host/Memory/VirtualRangeAllocatorTests.cpp
  Host/Processes/ELFImageTests.cpp
  Host/Processes/HandleTableTests.cpp
  Host/Processes/ProcessTests.cpp
  Host/Processes/SystemCallTests.cpp
  Host/Sync/AtomicTests.cpp
  Host/Sync/InterruptGuardTests.cpp
  Host/Sync/MutexTests.cpp
  Host/Sync/SemaphoreTests.cpp
  Host/Sync/SpinlockTests.cpp
  Host/Threads/KernelStackTests.cpp
  Host/Threads/SchedulerTests.cpp
  Host/Threads/WaitQueueTests.cpp
  Host/Time/ClockTests.cpp
)
target_link_libraries(
  HostTests PRIVATE
  KernelBoot
  KernelCore
  KernelMemory
  TestFramework
)
