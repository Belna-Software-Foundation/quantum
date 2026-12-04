# cmake -D GrubFile=<grub-file> -D KernelImage=<elf> -P CheckMultiboot2.cmake
# Fails the build if the kernel image has no valid Multiboot2 header.

execute_process(
  COMMAND ${GrubFile} --is-x86-multiboot2 ${KernelImage}
  RESULT_VARIABLE Result
)

if(NOT Result EQUAL 0)
  message(
    FATAL_ERROR
    "${KernelImage} has no valid Multiboot2 header "
    "(must be 8-byte aligned within the first 32 KiB)."
  )
endif()
