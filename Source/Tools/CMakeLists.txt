# Host-side tools, built with the host's own compiler and standard library.
# This is a standalone project; the top-level build drives it through
# CMake/HostTools.cmake. Add each tool as Source/Tools/<ToolName>/ with its own
# CMakeLists.txt and list it below.

cmake_minimum_required(VERSION 3.28)
project(QuantumTools LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# add_subdirectory(<ToolName>)
