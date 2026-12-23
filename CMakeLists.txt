cmake_minimum_required(VERSION 3.21)
project(samlike LANGUAGES C)

enable_testing()

add_subdirectory(tests)

add_library(samlike STATIC
  header.h
  samlike.h samlike.c)
