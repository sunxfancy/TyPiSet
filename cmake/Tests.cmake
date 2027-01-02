# Include at the project root so CTest writes artifacts in the build root.
set(sample "${PROJECT_SOURCE_DIR}/examples")
set(TYPISET_CFF_FONTS "" CACHE PATH "Directory with the Adobe CFF sample fonts")
set(TYPISET_SCRIPT_FONTS "" CACHE PATH "Directory with the Noto script sample fonts")
set(TYPISET_TEST_FONT "" CACHE FILEPATH "Optional TrueType font for Chinese tests")
option(TYPISET_REQUIRE_PYTHON_TESTS "Fail Python checks instead of skipping when packages are missing" OFF)
# Resolve optional font paths before CTest changes the working directory.
foreach(font_var IN ITEMS TYPISET_TEST_FONT TYPISET_CFF_FONTS TYPISET_SCRIPT_FONTS)
  if(${font_var})
    get_filename_component(${font_var} "${${font_var}}" ABSOLUTE)
    file(TO_CMAKE_PATH "${${font_var}}" ${font_var})
  endif()
endforeach()
find_package(Python3 COMPONENTS Interpreter QUIET)
if(TYPISET_REQUIRE_PYTHON_TESTS AND NOT Python3_Interpreter_FOUND)
  message(FATAL_ERROR "Python 3 is required for document checks")
endif()

function(typiset_optional_python_test name)
  if(NOT TYPISET_REQUIRE_PYTHON_TESTS)
    set_tests_properties(${name} PROPERTIES SKIP_RETURN_CODE 77)
  endif()
endfunction()

add_executable(typiset_tests
  tests/pipeline.cpp
  tests/unicode.cpp
  tests/parser.cpp
  tests/book.cpp
  tests/css_stage.cpp
  tests/layout_stage.cpp
  tests/view_plan.cpp
  tests/media_stage.cpp
  tests/line_break_stage.cpp
  tests/conference_stage.cpp
  tests/grid_stage.cpp
  tests/cache_stage.cpp
  tests/float_stage.cpp
  tests/footnote_stage.cpp
  tests/session_stage.cpp
  tests/native_syntax.cpp
  tests/coverage_diagrams.cpp
  tests/convert.cpp
  tests/package_natives.cpp
)
target_include_directories(typiset_tests PRIVATE "${PROJECT_SOURCE_DIR}/src")
target_link_libraries(typiset_tests PRIVATE typiset_compiler zeroerr harfbuzz)
target_compile_definitions(typiset_tests PRIVATE
  TYPISET_EXAMPLES="${sample}"
  TYPISET_CONVERT="${PROJECT_SOURCE_DIR}/tests/convert")
typiset_compile_options(typiset_tests)

# Compare extracted PDF text with tests/golden/<stem>.txt when a golden exists.
function(typiset_test_extract pdf producer)
  if(NOT Python3_Interpreter_FOUND)
    return()
  endif()
  get_filename_component(stem "${pdf}" NAME_WE)
  if(NOT EXISTS "${PROJECT_SOURCE_DIR}/tests/golden/${stem}.txt")
    return()
  endif()
  set_tests_properties(${producer} PROPERTIES FIXTURES_SETUP "pdf_${stem}")
  add_test(NAME extract_${stem} COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/pdf_extract.py"
    "${CMAKE_CURRENT_BINARY_DIR}/${pdf}")
  set_tests_properties(extract_${stem} PROPERTIES FIXTURES_REQUIRED "pdf_${stem}")
  typiset_optional_python_test(extract_${stem})
endfunction()

# Compile once per document. The fixture also works with filtered or parallel runs.
function(typiset_test_document name phone)
  set(compile_test "compile_${name}")
  if(name STREQUAL "math")
    set(compile_test math_document)
  endif()
  add_test(NAME ${compile_test} COMMAND typiset build
    "${sample}/${name}.md" "${name}.typs" ${ARGN})
  set_tests_properties(${compile_test} PROPERTIES FIXTURES_SETUP ${name})
  foreach(size IN ITEMS 595x842 ${phone})
    add_test(NAME ${name}_${size} COMMAND typiset export
      "${name}.typs" "${name}-${size}.pdf" --target ${size} --format pdf)
    set_tests_properties(${name}_${size} PROPERTIES FIXTURES_REQUIRED ${name})
    typiset_test_extract("${name}-${size}.pdf" ${name}_${size})
  endforeach()
endfunction()

# Each optional font suite enables both unit and end-to-end coverage.
if(TYPISET_CFF_FONTS)
  target_compile_definitions(typiset_tests PRIVATE TYPISET_CFF_FONTS="${TYPISET_CFF_FONTS}")
  typiset_test_document(outlines 300x640
    --style "${sample}/outlines.scss"
    --font "${TYPISET_CFF_FONTS}/SourceHanSansCN-Regular.otf"
    --font "${TYPISET_CFF_FONTS}/SourceSerif4-Regular.otf"
    --font-italic "${TYPISET_CFF_FONTS}/SourceSerif4-It.otf")
endif()
if(TYPISET_SCRIPT_FONTS)
  target_compile_definitions(typiset_tests PRIVATE TYPISET_SCRIPT_FONTS="${TYPISET_SCRIPT_FONTS}")
  typiset_test_document(scripts 300x640
    --style "${sample}/scripts.scss"
    --font "${TYPISET_SCRIPT_FONTS}/NotoSerif.ttf"
    --font "${TYPISET_SCRIPT_FONTS}/NotoSerifSC.ttf"
    --font "${TYPISET_SCRIPT_FONTS}/NotoSansArabic.ttf"
    --font "${TYPISET_SCRIPT_FONTS}/NotoSansHebrew.ttf"
    --font "${TYPISET_SCRIPT_FONTS}/NotoSansDevanagari.ttf"
    --font-italic "${TYPISET_SCRIPT_FONTS}/NotoSerifItalic.ttf"
    --font-bold "${TYPISET_SCRIPT_FONTS}/NotoSerif.ttf"
    --font-bold "${TYPISET_SCRIPT_FONTS}/NotoSerifSC.ttf")
endif()
if(TYPISET_TEST_FONT)
  target_compile_definitions(typiset_tests PRIVATE TYPISET_TEST_FONT="${TYPISET_TEST_FONT}")
  typiset_test_document(chinese 280x540
    --style "${sample}/chinese.scss" --font "${TYPISET_TEST_FONT}")
endif()

if(TYPISET_PINYIN AND (ICU_FOUND OR (MSVC AND TYPISET_WINDOWS_ICU)))
  target_compile_definitions(typiset_tests PRIVATE TYPISET_TEST_PINYIN)
endif()
add_test(NAME pipeline COMMAND typiset_tests)
foreach(name IN ITEMS figures grid align proofs steps measurements ions refs listings flow)
  typiset_test_document(${name} 280x540)
endforeach()
foreach(name IN ITEMS engineering methods lab)
  typiset_test_document(${name} 280x540 --style "${sample}/${name}.scss")
endforeach()
typiset_test_document(linked 280x540 --style "${sample}/linked.scss" --bib "${sample}/references.bib")
typiset_test_document(citations 280x540 --bib "${sample}/references.bib")
typiset_test_document(domains 280x540 --package "${sample}/stats.mjs" --style "${sample}/domains.scss")
typiset_test_document(math 320x600 --script "${sample}/math.js")
add_test(NAME compile_series COMMAND typiset build "${sample}/series.md" series.typs)

# Compare Sass syntaxes independently of the unstyled paper fixture below.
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
  typiset_test_extract("${size}.pdf" export_${size})
endforeach()

# Build each manuscript once per author policy, then reflow across targets.
foreach(paper IN ITEMS ieee acm)
  foreach(mode IN ITEMS signed review)
    set(stem "${paper}")
    set(args --style "${sample}/${paper}.scss")
    set(sizes 612x792 595x842 280x540)
    if(mode STREQUAL "review")
      set(stem "${paper}-review")
      list(APPEND args --script "${sample}/review.js" --line-numbers continuous)
      set(sizes 612x792)
    endif()
    if(paper STREQUAL "acm")
      list(APPEND sizes 540x720)
    endif()
    add_test(NAME compile_${stem} COMMAND typiset build
      "${sample}/${paper}.md" "${stem}.typs" ${args})
    set_tests_properties(compile_${stem} PROPERTIES FIXTURES_SETUP ${stem})
    foreach(size IN LISTS sizes)
      set(file "${stem}-${size}")
      list(APPEND paper_fixtures "${file}")
      list(APPEND paper_proofs "${file}.pdf")
      add_test(NAME render_${file} COMMAND typiset export "${stem}.typs"
        "${file}.pdf" --target ${size} --format pdf)
      set_tests_properties(render_${file} PROPERTIES FIXTURES_REQUIRED ${stem} FIXTURES_SETUP ${file})
      if(Python3_Interpreter_FOUND)
        add_test(NAME check_${file} COMMAND "${Python3_EXECUTABLE}"
          "${PROJECT_SOURCE_DIR}/tests/conference_pdf.py" "${file}.pdf" ${size}
          "$<TARGET_FILE:typiset>" "${stem}.typs")
        set_tests_properties(check_${file} PROPERTIES FIXTURES_REQUIRED ${file})
        typiset_optional_python_test(check_${file})
      endif()
    endforeach()
  endforeach()
endforeach()

if(Python3_Interpreter_FOUND)
  add_test(NAME check_edition COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/edition.py" "$<TARGET_FILE:typiset>")
  add_test(NAME check_live_preview COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/live_preview.py" "$<TARGET_FILE:typiset>")
  set_tests_properties(check_live_preview PROPERTIES TIMEOUT 45)
  add_test(NAME check_watch COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/watch.py" "$<TARGET_FILE:typiset>")
  add_test(NAME check_reference_flow COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/reference_flow.py" "$<TARGET_FILE:typiset>")
  typiset_optional_python_test(check_reference_flow)
  add_test(NAME check_heading_indent COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/heading_indent.py" "$<TARGET_FILE:typiset>")
  typiset_optional_python_test(check_heading_indent)
  add_test(NAME paper_pdf_compat COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/pdf_compat.py" ${paper_proofs})
  set_tests_properties(paper_pdf_compat PROPERTIES FIXTURES_REQUIRED "${paper_fixtures}")
  typiset_optional_python_test(paper_pdf_compat)
  add_test(NAME review_credits COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/review_credits.py" "$<TARGET_FILE:typiset>")
  typiset_optional_python_test(review_credits)
  add_test(NAME paper_init COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/paper_init.py" "$<TARGET_FILE:typiset>")
  set_tests_properties(paper_init PROPERTIES TIMEOUT 120)
endif()

if(Python3_Interpreter_FOUND AND TYPISET_SCRIPT_FONTS)
  add_test(NAME paper_fonts COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/paper_fonts.py" "$<TARGET_FILE:typiset>"
    "${sample}" "${TYPISET_SCRIPT_FONTS}")
  typiset_optional_python_test(paper_fonts)
endif()

if(Python3_Interpreter_FOUND)
  add_test(NAME diagnostics COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/diagnostics.py" "$<TARGET_FILE:typiset>")
  add_test(NAME convert_latex COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/convert_latex.py" "$<TARGET_FILE:typiset>")
  typiset_optional_python_test(convert_latex)
  add_test(NAME wide_proof COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/wide_proof.py" "$<TARGET_FILE:typiset>" "${sample}")
  typiset_optional_python_test(wide_proof)
  add_test(NAME citation_groups COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/citation_groups.py" "$<TARGET_FILE:typiset>" "${sample}")
  typiset_optional_python_test(citation_groups)
  add_test(NAME paragraph_warnings COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/paragraph_warnings.py" "$<TARGET_FILE:typiset>")
  add_test(NAME page_edges COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/page_edges.py" "$<TARGET_FILE:typiset>")
  typiset_optional_python_test(page_edges)
  add_test(NAME internal_links COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/internal_links.py" "$<TARGET_FILE:typiset>")
  typiset_optional_python_test(internal_links)
  add_test(NAME doi_export COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/doi_export.py" "$<TARGET_FILE:typiset>")
  typiset_optional_python_test(doi_export)
  add_test(NAME split_notes COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/split_notes.py" "$<TARGET_FILE:typiset>")
  typiset_optional_python_test(split_notes)
endif()

add_executable(typiset_layout_benchmark EXCLUDE_FROM_ALL tests/layout_benchmark.cpp)
target_link_libraries(typiset_layout_benchmark PRIVATE typiset_compiler)
typiset_compile_options(typiset_layout_benchmark)

if(Python3_Interpreter_FOUND)
  get_target_property(cli_sources typiset SOURCES)
  get_target_property(engine_sources typiset_engine SOURCES)
  get_target_property(compiler_sources typiset_compiler SOURCES)
  add_test(NAME architecture_rules COMMAND "${Python3_EXECUTABLE}" -B
    "${PROJECT_SOURCE_DIR}/tests/test_architecture.py")
  add_test(NAME architecture COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/check_architecture.py"
    --engine ${engine_sources} --compiler ${compiler_sources} --cli ${cli_sources})
endif()

# Previously standalone compatibility probes. Compile all of them even when the
# historical output expectations are not part of the default test suite.
option(TYPISET_LEGACY_COVERAGE "Run historical compatibility probes with CTest" OFF)
foreach(area IN ITEMS biblio engine layout plots science)
  set(target typiset_coverage_${area})
  add_executable(${target} tests/coverage_${area}.cpp)
  target_compile_definitions(${target} PRIVATE TYPISET_EXAMPLES="${sample}")
  target_link_libraries(${target} PRIVATE typiset_compiler)
  if(area STREQUAL "plots")
    target_link_libraries(${target} PRIVATE zeroerr)
  endif()
  typiset_compile_options(${target})
  if(TYPISET_LEGACY_COVERAGE OR area STREQUAL "layout")
    add_test(NAME coverage_${area} COMMAND ${target})
  endif()
endforeach()

if(Python3_Interpreter_FOUND AND TYPISET_TEST_FONT)
  add_test(NAME real_articles COMMAND "${Python3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/tests/real_documents.py" "$<TARGET_FILE:typiset>"
    articles --font "${TYPISET_TEST_FONT}")
  typiset_optional_python_test(real_articles)
  set_tests_properties(real_articles PROPERTIES LABELS corpus)
endif()

if(Python3_Interpreter_FOUND AND TYPISET_SCRIPT_FONTS)
  find_file(TYPISET_SYMBOL_FONT DejaVuSans.ttf HINTS "${TYPISET_SCRIPT_FONTS}" /usr/share/fonts/truetype/dejavu)
  if(TYPISET_SYMBOL_FONT)
    add_test(NAME real_papers COMMAND "${Python3_EXECUTABLE}"
      "${PROJECT_SOURCE_DIR}/tests/real_documents.py" "$<TARGET_FILE:typiset>"
      papers --font "${TYPISET_SCRIPT_FONTS}/NotoSerif.ttf"
      --font "${TYPISET_SYMBOL_FONT}"
      --font-italic "${TYPISET_SCRIPT_FONTS}/NotoSerifItalic.ttf")
    typiset_optional_python_test(real_papers)
    set_tests_properties(real_papers PROPERTIES LABELS corpus)
  endif()
endif()

if(Python3_Interpreter_FOUND AND TYPISET_SCRIPT_FONTS AND TYPISET_SYMBOL_FONT)
  function(typiset_corpus_test group cases)
    add_test(NAME real_${group} COMMAND "${Python3_EXECUTABLE}"
      "${PROJECT_SOURCE_DIR}/tests/corpus_test.py" "$<TARGET_FILE:typiset>" "${cases}"
      --font "${TYPISET_SCRIPT_FONTS}/NotoSerif.ttf"
      --font "${TYPISET_SYMBOL_FONT}"
      --font "${TYPISET_SCRIPT_FONTS}/NotoSerifSC.ttf"
      --font "${TYPISET_SCRIPT_FONTS}/NotoSansArabic.ttf"
      --font "${TYPISET_SCRIPT_FONTS}/NotoSansDevanagari.ttf")
    typiset_optional_python_test(real_${group})
    set_tests_properties(real_${group} PROPERTIES TIMEOUT 420 LABELS corpus)
  endfunction()
  typiset_corpus_test(joss "3009,3020,3022")
  typiset_corpus_test(manuals "asm,go_spec")
  typiset_corpus_test(multilingual "ar,fa,hi")
  add_test(NAME visual_quality COMMAND "${Python3_EXECUTABLE}"
      "${PROJECT_SOURCE_DIR}/tests/test_visual_quality.py")
  typiset_corpus_test(textbooks "29785,38769")
  set_tests_properties(real_textbooks PROPERTIES TIMEOUT 900)
  typiset_corpus_test(book "austen")
endif()
