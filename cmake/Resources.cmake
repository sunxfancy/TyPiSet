# Keep the large intermediate strings local to each generator.
function(typiset_embed_scripts)
  # Each file is a separate ES module. The compiler loads them by name.
  file(GLOB translations CONFIGURE_DEPENDS RELATIVE "${PROJECT_SOURCE_DIR}"
    "${PROJECT_SOURCE_DIR}/packages/locales/*.mjs")
  set(modules
    tools/math-api.mjs
    tools/syntax-api.mjs
    tools/cascade.mjs
    tools/tree.mjs
    tools/dsl.mjs
    packages/index.mjs
    packages/i18n.mjs
    packages/format.mjs
    ${translations}
    packages/academic.mjs
    packages/algorithms.mjs
    packages/chemistry.mjs
    packages/units.mjs
    packages/statistics.mjs
    packages/tables.mjs
    packages/charts.mjs
    packages/flow.mjs
    packages/circuit.mjs
    packages/sequence.mjs
    packages/gantt.mjs
    packages/plot.mjs
    packages/listings.mjs
    packages/refs.mjs
    packages/bibliography.mjs
    packages/citations.mjs
    packages/figures.mjs
    packages/align.mjs
  )
  set(entries "")
  foreach(module IN LISTS modules)
    set(path "${PROJECT_SOURCE_DIR}/${module}")
    file(READ "${path}" code)
    string(APPEND entries
      "  {\"typiset:/${module}\", R\"TYPISET(${code})TYPISET\"},\n")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${path}")
  endforeach()
  set(header
    "#pragma once\nstruct EmbeddedScript {\n  const char *name;\n  const char *source;\n};\ninline constexpr EmbeddedScript embedded_scripts[] = {\n${entries}};\n")
  set(output "${CMAKE_CURRENT_BINARY_DIR}/generated/scripts.hpp")
  file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/generated")
  if(EXISTS "${output}")
    file(READ "${output}" previous)
  else()
    set(previous "")
  endif()
  if(NOT previous STREQUAL header)
    file(WRITE "${output}" "${header}")
  endif()
endfunction()

function(typiset_embed_fonts)
  # Embed the small, pinned Computer Modern font set. The CLI can run
  # outside the source tree and never reads font data from the document.
  file(GLOB_RECURSE tex_fonts CONFIGURE_DEPENDS "${microtex_SOURCE_DIR}/res/fonts/*.ttf")
  set(font_data "static const unsigned char* font_data(std::string_view name) {\n")
  foreach(font IN LISTS tex_fonts)
    get_filename_component(filename "${font}" NAME)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${font}")
    file(READ "${font}" hex HEX)
    string(REGEX REPLACE "(..)" "0x\\1," bytes "${hex}")
    string(APPEND font_data "if(name == \"${filename}\"){ static const unsigned char data[] = {${bytes}}; return data; }\n")
  endforeach()
  string(APPEND font_data "throw std::runtime_error(\"Unknown TeX font\"); }\n")
  file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/generated/math-fonts.hpp" CONTENT "${font_data}")
  file(GLOB_RECURSE font_licenses CONFIGURE_DEPENDS "${microtex_SOURCE_DIR}/res/fonts/*.txt")
  file(COPY "${microtex_SOURCE_DIR}/LICENSE" ${font_licenses} DESTINATION "${CMAKE_CURRENT_BINARY_DIR}/licenses/tex-fonts")
endfunction()
