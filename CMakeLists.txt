cmake_minimum_required(VERSION 3.21)
project(samlike LANGUAGES C)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

enable_testing()

add_subdirectory(tests)

add_library(samlike STATIC
  header.h
  samtypes.h
  samlike.h samlike.c)
