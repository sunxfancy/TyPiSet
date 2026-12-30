# Keep starter projects available when the compiler runs away from its checkout.
function(typiset_embed_papers target)
  set(header "#pragma once\nnamespace paper_source {\n")
  foreach(asset IN ITEMS ieee.scss acm.scss _conference.scss review.js
      starters/ieee.md starters/acm.md LICENSE)
    set(path "${PROJECT_SOURCE_DIR}/examples/${asset}")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${path}")
    file(READ "${path}" body)
    string(MAKE_C_IDENTIFIER "${asset}" id)
    string(APPEND header "constexpr char ${id}[] = R\"Paper(${body})Paper\";\n")
  endforeach()
  file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/generated/papers.hpp"
    CONTENT "${header}}\n")
  target_include_directories(${target} PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
  target_sources(${target} PRIVATE src/paper_init.cpp)
endfunction()
