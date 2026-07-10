cmake_minimum_required(VERSION 3.16)

project(libltc LANGUAGES C)

set(CMAKE_SUPPRESS_REGENERATION ON)
set(CMAKE_SHARED_LIBRARY_PREFIX "")

if(MSVC)
  add_compile_options(/W4 /MP /wd4244 /wd4267 /wd4389)
endif()

include_directories(
  "src"
)

if(MSVC)
  add_compile_options(/W4 /MP /wd4996)
  set(CMAKE_SHARED_LINKER_FLAGS "/DEF:libltc.def")
endif()

file(GLOB_RECURSE HEADERS
  "src/*.h"
)

file(GLOB_RECURSE SOURCES
  "src/*.c"
)

add_library(${PROJECT_NAME} SHARED ${HEADERS} ${SOURCES} libltc.def)