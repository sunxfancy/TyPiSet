cmake_minimum_required(VERSION 3.28)
project(TyPiSet VERSION 0.1.0 LANGUAGES C CXX)

option(TYPISET_READER_ONLY "Build only the layout engine and export CLI" OFF)
option(TYPISET_WARNINGS "Enable additional diagnostics on project targets" OFF)

function(typiset_compile_options target)
  if(MSVC)
    target_compile_options(${target} PRIVATE /utf-8)
    if(TYPISET_WARNINGS)
      target_compile_options(${target} PRIVATE /W4)
    endif()
  elseif(TYPISET_WARNINGS AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
  endif()
endfunction()

include(CTest)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(cmake/Dependencies.cmake)
# Both the compiler and the standalone reader use independent Zstd frames.
set(ZSTD_BUILD_PROGRAMS OFF)
set(ZSTD_BUILD_TESTS OFF)
set(ZSTD_BUILD_SHARED OFF)
set(ZSTD_BUILD_STATIC ON)
set(ZSTD_MULTITHREAD_SUPPORT OFF)
set(ZSTD_LEGACY_SUPPORT OFF)
FetchContent_Declare(zstd SOURCE_SUBDIR build/cmake
  URL https://codeload.github.com/facebook/zstd/zip/refs/tags/v1.5.7
  URL_HASH SHA256=7897BC5D620580D9B7CD3539C44B59D78F3657D33663FE97A145E07B4EBD69A4)
FetchContent_MakeAvailable(zstd)
include(cmake/Licenses.cmake)
include(cmake/Native.cmake)
include(cmake/Resources.cmake)

# Both build modes share the layout engine and the same CLI entry point.
# Display multline is rebroken during layout, so the reader links the math renderer.
typiset_embed_fonts()
add_library(typiset_engine STATIC
  src/article_session.cpp
  src/block_layout.cpp
  src/composite_layout.cpp
  src/book.cpp
  src/flow.cpp
  src/format.cpp
  src/grid.cpp
  src/layout.cpp
  src/layout_object.cpp
  src/localization.cpp
  src/math_render.cpp
  src/measurements.cpp
  src/view_plan.cpp
  src/edition.cpp
  src/objects.cpp
  src/page_decoration.cpp
  src/pagination.cpp
  src/paragraph.cpp
  src/pdf.cpp
  src/pdf_content.cpp
  src/pdf_document.cpp
  src/publication.cpp
  src/reading.cpp
  src/search_segment.cpp
  src/shaping.cpp
  src/structure.cpp
  src/text_metrics.cpp
  src/typeset.cpp
  src/unicode_wrap.cpp
  src/xml.cpp
)
target_include_directories(typiset_engine PUBLIC include)
target_include_directories(typiset_engine PRIVATE
  "${CMAKE_CURRENT_BINARY_DIR}/generated"
  "${stb_SOURCE_DIR}"
)
target_link_libraries(typiset_engine PRIVATE harfbuzz harfbuzz-subset native_tex typiset_bidi libzstd_static)
typiset_compile_options(typiset_engine)

add_executable(typiset_flow_example EXCLUDE_FROM_ALL examples/flow/regions.cpp)
target_link_libraries(typiset_flow_example PRIVATE typiset_engine)

add_executable(typiset_search_bench EXCLUDE_FROM_ALL tests/search_bench.cpp)
target_link_libraries(typiset_search_bench PRIVATE typiset_engine)

add_executable(typiset_navigation EXCLUDE_FROM_ALL tests/navigation.cpp)
target_link_libraries(typiset_navigation PRIVATE typiset_engine)
if(WIN32)
  target_link_libraries(typiset_navigation PRIVATE psapi)
endif()

add_executable(typiset src/main.cpp)
typiset_compile_options(typiset)
if(TYPISET_READER_ONLY)
  target_compile_definitions(typiset PRIVATE TYPISET_READER_ONLY)
  target_link_libraries(typiset PRIVATE typiset_engine)
  return()
endif()

# Only the compiler parses Markdown, executes scripts and embeds document fonts.
FetchContent_Declare(httplib SOURCE_SUBDIR no-subproject
  URL https://codeload.github.com/yhirose/cpp-httplib/tar.gz/refs/tags/v0.73.0
  URL_HASH SHA256=edb729bc92a6df6ccc803fca25177a051cc3263397a8e234d12ca1520651da69)
FetchContent_MakeAvailable(httplib)
target_include_directories(typiset SYSTEM PRIVATE "${httplib_SOURCE_DIR}")
target_sources(typiset PRIVATE src/live_preview.cpp)
FetchContent_Declare(pdfjs SOURCE_SUBDIR no-subproject
  URL https://registry.npmjs.org/pdfjs-dist/-/pdfjs-dist-4.10.38.tgz
  URL_HASH SHA256=1011b38553532d7078c59f26b15a471f8dae00f101b60e2add9b8511737a1ce0)
FetchContent_MakeAvailable(pdfjs)
add_custom_command(TARGET typiset POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:typiset>/pdfjs"
  COMMAND ${CMAKE_COMMAND} -E copy_if_different
    "${pdfjs_SOURCE_DIR}/build/pdf.min.mjs"
    "${pdfjs_SOURCE_DIR}/build/pdf.worker.min.mjs"
    "${pdfjs_SOURCE_DIR}/LICENSE"
    "$<TARGET_FILE_DIR:typiset>/pdfjs" VERBATIM)

include(cmake/Papers.cmake)
typiset_embed_papers(typiset)
typiset_embed_scripts()

add_library(typiset_compiler STATIC
  src/article.cpp
  src/compiler.cpp
  src/lower_links.cpp
  src/figure.cpp
  src/font_selection.cpp
  src/font_subset.cpp
  src/markdown.cpp
  src/script_runtime.cpp
  src/native_syntax.cpp
  src/package_natives.cpp
  src/i18n.cpp
  src/numeric.cpp
  src/units.cpp
  src/bibliography.cpp
  src/bibliography_format.cpp
  src/citation.cpp
  src/syntax.cpp
  src/math.cpp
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
typiset_compile_options(typiset_compiler)
# Only the compiler needs transliteration. Keep indexed readers ICU-free.
option(TYPISET_PINYIN "Enable ICU-backed pinyin bibliography sorting when available" ON)
option(TYPISET_REQUIRE_PINYIN "Fail configuration when ICU pinyin sorting is unavailable" OFF)
option(TYPISET_STATIC_ICU "Use static ICU libraries for portable Unix packages" OFF)
if(TYPISET_PINYIN)
  if(TYPISET_STATIC_ICU)
    block()
      set(CMAKE_FIND_LIBRARY_SUFFIXES ".a")
      find_package(ICU REQUIRED COMPONENTS i18n uc data)
    endblock()
    set(ICU_FOUND TRUE)
  else()
    find_package(ICU QUIET COMPONENTS uc i18n)
  endif()
  if(ICU_FOUND)
    target_link_libraries(typiset_compiler PRIVATE ICU::i18n ICU::uc)
    if(TYPISET_STATIC_ICU)
      target_link_libraries(typiset_compiler PRIVATE ICU::data ${CMAKE_DL_LIBS})
      target_compile_definitions(typiset_compiler PRIVATE U_STATIC_IMPLEMENTATION)
    endif()
    target_compile_definitions(typiset_compiler PRIVATE TYPISET_ICU)
    message(STATUS "ICU pinyin sorting enabled")
  elseif(MSVC)
    include(CheckIncludeFileCXX)
    check_include_file_cxx(icu.h TYPISET_WINDOWS_ICU)
    if(TYPISET_WINDOWS_ICU)
      target_link_libraries(typiset_compiler PRIVATE icu)
      target_compile_definitions(typiset_compiler PRIVATE TYPISET_WINDOWS_ICU)
      message(STATUS "Windows ICU pinyin sorting enabled")
    endif()
  endif()
endif()
if(TYPISET_REQUIRE_PINYIN AND NOT (TYPISET_PINYIN AND (ICU_FOUND OR TYPISET_WINDOWS_ICU)))
  message(FATAL_ERROR "ICU is required for pinyin bibliography sorting")
endif()
target_link_libraries(typiset PRIVATE typiset_compiler)

if(BUILD_TESTING)
  include(cmake/Tests.cmake)
endif()

# A dedicated component keeps third-party development targets out of archives.
include(cmake/Install.cmake)
