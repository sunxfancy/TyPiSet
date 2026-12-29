# Keep the large intermediate strings local to each generator.
function(typiset_embed_scripts)
  # Load the runtime first. Built-in packages register against that API.
  set(MATH_API "")
  set(modules
    tools/math-api.js
    tools/tree.js
    tools/dsl.js
    packages/academic.js
    packages/algorithms.js
    packages/chemistry.js
    packages/units.js
    packages/statistics.js
    packages/tables.js
    packages/charts.js
    packages/flow.js
    packages/circuit.js
    packages/sequence.js
    packages/gantt.js
    packages/plot.js
    packages/listings.js
    packages/refs.js
    packages/bibliography.js
    packages/citations.js
    packages/figures.js
    packages/align.js
  )
  foreach(module IN LISTS modules)
    file(READ "${module}" code)
    string(APPEND MATH_API "${code}\n)TYPISET\" R\"TYPISET(")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${module}")
  endforeach()
  configure_file(src/math-api.hpp.in generated/math-api.hpp @ONLY)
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
