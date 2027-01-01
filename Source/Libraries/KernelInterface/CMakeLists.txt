# KernelInterface: what the kernel and the programs have to agree on, which are
# the numbers of handles and of system calls. Both sides are built with these
# headers, and a program sees nothing else of the kernel. Like Core's, they are
# included by name alone: <SystemCall.hpp>.

add_library(KernelInterface INTERFACE)
target_include_directories(
  KernelInterface INTERFACE
  ${CMAKE_CURRENT_SOURCE_DIR}
)
target_link_libraries(KernelInterface INTERFACE Core)
