cmake_minimum_required(VERSION 3.21)
project(samlike LANGUAGES C)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

enable_testing()

add_library(samlike STATIC
  header.h
  samtypes.h
  sammem.h sammem.c
  cpu.h cpu.c
  opcodes.h opcodes.c
  port_interface.h port_interface.c
  samlike.h samlike.c)

add_subdirectory(samcode)
add_subdirectory(port_modules)
add_subdirectory(tests)
