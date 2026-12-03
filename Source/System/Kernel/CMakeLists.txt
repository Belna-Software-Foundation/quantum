# Everything except the entry point goes into one static library, so code that
# nothing references yet is left out of the image.

# Arch/Arch.hpp selects the arch's headers; this selects its sources.
if(ArchitectureFamily STREQUAL x86)
  set(ArchSources Arch/x86/Serial.cpp)
endif()

add_library(
  KernelLibrary STATIC
  CompilerSupport.cpp
  Memory/PageAllocator.cpp
  ${ArchSources}
)
target_link_libraries(KernelLibrary PUBLIC KernelOptions)

# Each arch variant's folder holds its Layout.hpp, Entry.S and Kernel.ld.
set(VariantDirectory Arch/${ArchitectureFamily}/${Architecture})

AddKernelTarget(
  NAME Kernel
  LINKER_SCRIPT ${VariantDirectory}/Kernel.ld
  SOURCES
    Main.cpp
    ${VariantDirectory}/Entry.S
  LIBRARIES
    KernelLibrary
    Multiboot2Header
)
