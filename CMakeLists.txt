cmake_minimum_required(VERSION 3.28)
project(TyPiSet VERSION 0.1.0 LANGUAGES C CXX)

option(TYPISET_READER_ONLY "Build only the layout engine and export CLI" OFF)
include(CTest)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(cmake/Dependencies.cmake)

# Both build modes share the layout engine and the same CLI entry point.
add_library(typiset_engine STATIC
  src/format.cpp
  src/layout.cpp
  src/pdf.cpp
  src/shaping.cpp
  src/typeset.cpp
)
target_include_directories(typiset_engine PUBLIC include)
target_link_libraries(typiset_engine PRIVATE harfbuzz typiset_bidi)

add_executable(typiset src/main.cpp)
if(TYPISET_READER_ONLY)
  target_compile_definitions(typiset PRIVATE TYPISET_READER_ONLY)
  target_link_libraries(typiset PRIVATE typiset_engine)
  return()
endif()

# Only the compiler parses Markdown, executes scripts and embeds fonts.
include(cmake/Native.cmake)
include(cmake/Resources.cmake)
typiset_embed_scripts()
typiset_embed_fonts()

add_library(typiset_compiler STATIC
  src/article.cpp
  src/compiler.cpp
  src/figure.cpp
  src/font_selection.cpp
  src/font_subset.cpp
  src/markdown.cpp
  src/script_runtime.cpp
  src/math.cpp
  src/math_render.cpp
  src/styles.cpp
)
target_include_directories(typiset_compiler PRIVATE
  "${CMAKE_CURRENT_BINARY_DIR}/generated"
  "${stb_SOURCE_DIR}"
)
target_link_libraries(typiset_compiler
  PUBLIC typiset_engine
  PRIVATE qjs native_tex native_sass harfbuzz harfbuzz-subset
)
if(MSVC)
  target_compile_options(typiset_compiler PRIVATE /utf-8)
endif()
target_link_libraries(typiset PRIVATE typiset_compiler)

if(BUILD_TESTING)
  include(cmake/Tests.cmake)
endif()
