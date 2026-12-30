# Stage notices without merging different projects' identically named files.
function(typiset_notice component directory)
  foreach(name IN LISTS ARGN)
    configure_file("${directory}/${name}"
      "${PROJECT_BINARY_DIR}/licenses/${component}/${name}" COPYONLY)
  endforeach()
endfunction()

typiset_notice(typiset "${PROJECT_SOURCE_DIR}" LICENSE NOTICE
  TRADEMARKS.md TRADEMARKS.zh-CN.md THIRD_PARTY_NOTICES.md THIRD_PARTY_NOTICES.zh-CN.md)
typiset_notice(harfbuzz "${harfbuzz_SOURCE_DIR}" COPYING)
typiset_notice(sheenbidi "${sheenbidi_SOURCE_DIR}" LICENSE)
typiset_notice(zstd "${zstd_SOURCE_DIR}" LICENSE)

if(NOT TYPISET_READER_ONLY)
  typiset_notice(templates "${PROJECT_SOURCE_DIR}/examples" LICENSE)
  typiset_notice(quickjs "${quickjs_SOURCE_DIR}" LICENSE)
  typiset_notice(stb "${stb_SOURCE_DIR}" LICENSE)
  typiset_notice(tinyxml2 "${xml_SOURCE_DIR}" LICENSE.txt)
  typiset_notice(libsass "${libsass_SOURCE_DIR}" LICENSE COPYING)
  # Resources.cmake stages the vendored MicroTeX and math font notices.
  if(BUILD_TESTING)
    typiset_notice(zeroerr "${zeroerr_SOURCE_DIR}" LICENSE)
  endif()
endif()
