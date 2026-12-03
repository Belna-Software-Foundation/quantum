# cmake -D GrubMakeRescue=<grub-mkrescue> -D ImageRoot=<dir> -D BootImage=<iso>
#       -P MakeBootImage.cmake
# Runs grub-mkrescue quietly; shows its (verbose) output only on failure.

execute_process(
  COMMAND ${GrubMakeRescue} --output=${BootImage} ${ImageRoot}
  RESULT_VARIABLE Result
  OUTPUT_VARIABLE Output
  ERROR_VARIABLE Output
)

if(NOT Result EQUAL 0)
  message(FATAL_ERROR "grub-mkrescue failed:\n${Output}")
endif()
