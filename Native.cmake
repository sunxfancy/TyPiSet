# Fetch sources only. Upstream demo projects pull in GUI toolkits.
FetchContent_Declare(microtex SOURCE_SUBDIR no-subproject
  URL https://codeload.github.com/NanoMichael/MicroTeX/zip/0e3707f6dafebb121d98b53c64364d16fefe481d
  URL_HASH SHA256=9da82a0d05ff4edec080938570ac86e3024c8d461c2d739a5eb3b6259aa69c1a)
FetchContent_Declare(stb SOURCE_SUBDIR no-subproject
  URL https://codeload.github.com/nothings/stb/zip/21866938dc8288aec83f31bb02e655a0d3847cd7
  URL_HASH SHA256=29989d2654989c2212bbecfe689c36f54a77b383d02fdf647c90ea6c1ebca396)
FetchContent_Declare(xml SOURCE_SUBDIR no-subproject
  URL https://codeload.github.com/leethomason/tinyxml2/zip/refs/tags/11.0.0
  URL_HASH SHA256=1c35b8d8a586125d5e43380fd2137abbfde645183ed1641f86c815359320412f)
FetchContent_Declare(libsass SOURCE_SUBDIR no-subproject
  URL https://codeload.github.com/sass/libsass/zip/9bb4ebcc1484dd2f3a94a0e735464993ecbae986
  URL_HASH SHA256=c1dfc63bbff07c8e4040f4edcdb438b09ab5aaac032497387e939187ee5d0a80)
FetchContent_MakeAvailable(microtex stb xml libsass)

file(GLOB_RECURSE tex_sources "${microtex_SOURCE_DIR}/src/*.cpp")
list(FILTER tex_sources EXCLUDE REGEX "/(samples|platform)/")
add_library(native_tex STATIC ${tex_sources} "${xml_SOURCE_DIR}/tinyxml2.cpp")
target_include_directories(native_tex PUBLIC "${microtex_SOURCE_DIR}/src" "${xml_SOURCE_DIR}")
file(READ "${libsass_SOURCE_DIR}/Makefile.conf" manifest)
string(REGEX MATCHALL "[a-zA-Z0-9_/]+[.]cpp" sass_names "${manifest}")
set(sass_sources "${libsass_SOURCE_DIR}/src/cencode.c")
foreach(entry IN LISTS sass_names)
  string(REGEX MATCH "[a-zA-Z0-9_/]+[.]cpp" name "${entry}")
  list(APPEND sass_sources "${libsass_SOURCE_DIR}/src/${name}")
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

# Embed the small, pinned Computer Modern font set. The CLI can run
# outside the source tree and never reads font data from the document.
file(GLOB_RECURSE tex_fonts "${microtex_SOURCE_DIR}/res/fonts/*.ttf")
set(font_data "static const unsigned char* font_data(std::string_view name) {\n")
foreach(font IN LISTS tex_fonts)
  get_filename_component(filename "${font}" NAME)
  file(READ "${font}" hex HEX)
  string(REGEX REPLACE "(..)" "0x\\1," bytes "${hex}")
  string(APPEND font_data "if(name == \"${filename}\"){ static const unsigned char data[] = {${bytes}}; return data; }\n")
endforeach()
string(APPEND font_data "throw std::runtime_error(\"Unknown TeX font\"); }\n")
file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/generated/math-fonts.hpp" CONTENT "${font_data}")
file(GLOB_RECURSE font_licenses "${microtex_SOURCE_DIR}/res/fonts/*.txt")
file(COPY ${font_licenses} DESTINATION "${CMAKE_CURRENT_BINARY_DIR}/licenses/tex-fonts")
