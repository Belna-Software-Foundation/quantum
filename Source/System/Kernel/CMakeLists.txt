# The kernel image: Main.cpp and the entry code, linked against two static
# libraries, so code that nothing references yet is left out of the image.
#
# KernelMemory   memory management, shared with the host tests
#                (CMake/KernelMemorySources.cmake)
# KernelLibrary  everything else: the arch code, the seams' real
#                implementations, memory bring-up, page fault reports,
#                interrupt dispatch and the clock, boot information parsing
#                (the last three also built into the host tests), the
#                console, and the C/C++ runtime pieces

list(APPEND CMAKE_MODULE_PATH ${CMAKE_CURRENT_SOURCE_DIR}/CMake)
include(KernelOptions)
include(AddKernelTarget)
include(KernelMemorySources)

add_library(KernelMemory STATIC ${KernelMemorySources})
target_link_libraries(KernelMemory PUBLIC KernelOptions)

# Arch.hpp selects the arch's headers; this selects its sources. Code in x86/
# is valid on every x86 subarch.
if(ArchitectureFamily STREQUAL x86)
  set(ArchSources
    Arch/x86/Cpu.cpp
    Arch/x86/CurrentCpu.cpp
    Arch/x86/InterruptController.cpp
    Arch/x86/Serial.cpp
    Arch/x86/Timer.cpp
  )
endif()

if(Architecture STREQUAL i586)
  list(APPEND ArchSources
    Arch/x86/i586/Cpu.cpp
    Arch/x86/i586/DescriptorTables.asm
    Arch/x86/i586/DescriptorTables.cpp
    Arch/x86/i586/Exceptions.cpp
    Arch/x86/i586/Interrupts.asm
    Arch/x86/i586/Interrupts.cpp
    Arch/x86/i586/Memory/KernelMappings.cpp
    Arch/x86/i586/Memory/PageDirectory.cpp
    Arch/x86/i586/Memory/PhysicalMemory.cpp
  )
endif()

add_library(
  KernelLibrary STATIC
  Boot/Multiboot2Information.cpp
  CompilerSupport.cpp
  Console.cpp
  Interrupts/InterruptDispatcher.cpp
  Interrupts/Interrupts.cpp
  Memory/MemoryManager.cpp
  Memory/PageFault.cpp
  New.cpp
  Panic.cpp
  Sync/Spinlock.cpp
  Time/Clock.cpp
  Time/SystemClock.cpp
  ${ArchSources}
)
target_link_libraries(KernelLibrary PUBLIC KernelOptions)

# Each arch variant's folder holds its Layout.hpp, Entry.asm and Kernel.ld.
set(VariantDirectory Arch/${ArchitectureFamily}/${Architecture})

AddKernelTarget(
  NAME Kernel
  LINKER_SCRIPT ${VariantDirectory}/Kernel.ld
  SOURCES
    Main.cpp
    ${VariantDirectory}/Entry.asm
  LIBRARIES
    KernelMemory
    KernelLibrary
    Multiboot2Header
)
