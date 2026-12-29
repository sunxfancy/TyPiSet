# Local targets for dependencies whose upstream build systems we bypass.
set(microtex_SOURCE_DIR "${PROJECT_SOURCE_DIR}/third_party/microtex")
file(GLOB_RECURSE tex_sources CONFIGURE_DEPENDS "${microtex_SOURCE_DIR}/src/*.cpp")

add_library(native_tex STATIC ${tex_sources} "${xml_SOURCE_DIR}/tinyxml2.cpp")
target_include_directories(native_tex PUBLIC "${microtex_SOURCE_DIR}/src" "${xml_SOURCE_DIR}")

# Use LibSass’s own source manifest.
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${libsass_SOURCE_DIR}/Makefile.conf")
file(READ "${libsass_SOURCE_DIR}/Makefile.conf" manifest)
string(REGEX MATCHALL "[a-zA-Z0-9_/]+[.]cpp" sass_names "${manifest}")
set(sass_sources "${libsass_SOURCE_DIR}/src/cencode.c")
foreach(entry IN LISTS sass_names)
  list(APPEND sass_sources "${libsass_SOURCE_DIR}/src/${entry}")
endforeach()
add_library(native_sass STATIC ${sass_sources})
target_include_directories(native_sass PUBLIC "${libsass_SOURCE_DIR}/include" PRIVATE "${libsass_SOURCE_DIR}/src")
target_link_libraries(native_sass PRIVATE ${CMAKE_DL_LIBS})

foreach(dep native_tex native_sass)
  set_target_properties(${dep} PROPERTIES CXX_STANDARD 17)
  if(MSVC)
    target_compile_options(${dep} PRIVATE /utf-8 /MP4 /bigobj)
    target_compile_definitions(${dep} PRIVATE _CRT_SECURE_NO_WARNINGS)
  endif()
endforeach()
