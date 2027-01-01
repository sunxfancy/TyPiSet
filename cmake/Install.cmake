typiset_notice(httplib "${httplib_SOURCE_DIR}" LICENSE)
typiset_notice(pdfjs "${pdfjs_SOURCE_DIR}" LICENSE)
file(STRINGS "${PROJECT_SOURCE_DIR}/third_party/hyphen/en_us.hpp" hyphen_notice LIMIT_COUNT 6)
list(JOIN hyphen_notice "\n" hyphen_notice)
file(WRITE "${PROJECT_BINARY_DIR}/licenses/hyphen.txt" "${hyphen_notice}\n")
file(WRITE "${PROJECT_BINARY_DIR}/VERSION" "${PROJECT_VERSION}\n")

install(TARGETS typiset RUNTIME DESTINATION . COMPONENT runtime)
install(FILES "${pdfjs_SOURCE_DIR}/build/pdf.min.mjs"
              "${pdfjs_SOURCE_DIR}/build/pdf.worker.min.mjs"
              "${pdfjs_SOURCE_DIR}/LICENSE"
        DESTINATION pdfjs COMPONENT runtime)
install(DIRECTORY "${PROJECT_BINARY_DIR}/licenses/" DESTINATION licenses
        COMPONENT runtime PATTERN "zeroerr" EXCLUDE)
install(FILES "${PROJECT_BINARY_DIR}/VERSION" LICENSE NOTICE docs/QUICKSTART.md
        DESTINATION . COMPONENT runtime)
