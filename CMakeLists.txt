cmake_minimum_required(VERSION 3.28)
project(TyPiSet VERSION 0.1.0 LANGUAGES C CXX)
include(CTest)
include(FetchContent)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

FetchContent_Declare(quickjs EXCLUDE_FROM_ALL
  URL https://codeload.github.com/quickjs-ng/quickjs/zip/6a9fe9af5ca0bf7c49ae697edef44864272317d1
  URL_HASH SHA256=bae12d2c4daae37afeb7eab563b9cfaa8bfc4b6cda70a1cf2d494116f634814d)
FetchContent_MakeAvailable(quickjs)

include(Native.cmake)
add_library(typiset_engine STATIC src/typeset.cpp src/format.cpp src/layout.cpp src/pdf.cpp)
target_include_directories(typiset_engine PUBLIC include)
add_library(typiset_compiler STATIC src/article.cpp src/math_render.cpp src/math.cpp src/compiler.cpp src/styles.cpp)
file(READ tools/math-api.js MATH_API)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS tools/math-api.js)
configure_file(src/math-api.hpp.in generated/math-api.hpp @ONLY)
target_include_directories(typiset_compiler PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
target_link_libraries(typiset_compiler PUBLIC typiset_engine PRIVATE qjs native_tex native_sass)
target_include_directories(typiset_compiler PRIVATE "${stb_SOURCE_DIR}")
if(MSVC)
  target_compile_options(typiset_compiler PRIVATE /utf-8)
endif()
add_executable(typiset src/main.cpp)
target_link_libraries(typiset PRIVATE typiset_compiler)

if(BUILD_TESTING)
  FetchContent_Declare(zeroerr EXCLUDE_FROM_ALL
    URL https://codeload.github.com/sunxfancy/ZeroErr/zip/7f3aa7d09560220ac93a554cbd17e030a5244346
    URL_HASH SHA256=1f780988d6131e2a6e555f7ad9054bbbd487c460889519feb7b643a3160ff3aa)
  FetchContent_MakeAvailable(zeroerr)
  add_executable(typiset_tests tests/pipeline.cpp)
  target_link_libraries(typiset_tests PRIVATE typiset_compiler zeroerr)
  add_test(NAME pipeline COMMAND typiset_tests)
  set(sample "${CMAKE_CURRENT_SOURCE_DIR}/examples")
  add_test(NAME math_document COMMAND typiset build "${sample}/math.md"
           math.typs --script "${sample}/math.js")
  set_tests_properties(math_document PROPERTIES FIXTURES_SETUP math)
  foreach(size IN ITEMS 595x842 320x600)
    add_test(NAME math_${size} COMMAND typiset export math.typs
             math-${size}.pdf --target ${size} --format pdf)
    set_tests_properties(math_${size} PROPERTIES FIXTURES_REQUIRED math)
  endforeach()
  foreach(ext IN ITEMS sass scss)
    add_test(NAME style_${ext} COMMAND typiset build "${sample}/paper.md"
             ${ext}.typs --style "${sample}/paper.${ext}" --script "${sample}/build.js")
    set_tests_properties(style_${ext} PROPERTIES FIXTURES_SETUP styles)
  endforeach()
  add_test(NAME style_equivalence COMMAND ${CMAKE_COMMAND} -E compare_files sass.typs scss.typs)
  set_tests_properties(style_equivalence PROPERTIES FIXTURES_REQUIRED styles)
  add_test(NAME compile_sample COMMAND typiset build "${sample}/paper.md"
           paper.typs --script "${sample}/build.js")
  set_tests_properties(compile_sample PROPERTIES FIXTURES_SETUP paper)
  foreach(size IN ITEMS 595x842 320x600)
    add_test(NAME export_${size} COMMAND typiset export paper.typs
             ${size}.pdf --target ${size} --format pdf)
    set_tests_properties(export_${size} PROPERTIES FIXTURES_REQUIRED paper)
  endforeach()
endif()
