# Group pinned archives by the smallest build that needs them.
include(FetchContent)

# Shared by the standalone reader and the compiler.
FetchContent_Declare(harfbuzz EXCLUDE_FROM_ALL
  URL https://codeload.github.com/harfbuzz/harfbuzz/zip/refs/tags/10.4.0
  URL_HASH SHA256=1af1d03abfef15e556ba7bee2ef3b62643387836affffb66f458ce74dcbeba04)
if(NOT TYPISET_READER_ONLY)
  set(HB_BUILD_SUBSET ON CACHE BOOL "" FORCE)
else()
  set(HB_BUILD_SUBSET OFF CACHE BOOL "" FORCE)
endif()
FetchContent_MakeAvailable(harfbuzz)
# The core amalgamation already contains these translation units. A linker
# extracts both copies when the static subset archive is searched first.
if(NOT BUILD_SHARED_LIBS AND NOT TYPISET_READER_ONLY)
  get_target_property(hb_subset_src harfbuzz-subset SOURCES)
  list(FILTER hb_subset_src EXCLUDE REGEX "(hb-static|hb-number|hb-ot-cff[12]-table)[.]cc$")
  set_property(TARGET harfbuzz-subset PROPERTY SOURCES "${hb_subset_src}")
endif()

FetchContent_Declare(sheenbidi
  URL https://codeload.github.com/Tehreer/SheenBidi/zip/refs/tags/v2.6
  URL_HASH SHA256=52469e167978370e9e27cd9f817ea5aaab70405096036988fa97d06cdeaffe43)
FetchContent_MakeAvailable(sheenbidi)
add_library(typiset_bidi STATIC "${sheenbidi_SOURCE_DIR}/Source/SheenBidi.c")
target_include_directories(typiset_bidi PUBLIC "${sheenbidi_SOURCE_DIR}/Headers")
target_compile_definitions(typiset_bidi PRIVATE SB_CONFIG_UNITY)

if(TYPISET_READER_ONLY)
  return()
endif()

# Compiler dependencies. For header/source-only imports skip upstream demos.
FetchContent_Declare(quickjs EXCLUDE_FROM_ALL
  URL https://codeload.github.com/quickjs-ng/quickjs/zip/6a9fe9af5ca0bf7c49ae697edef44864272317d1
  URL_HASH SHA256=bae12d2c4daae37afeb7eab563b9cfaa8bfc4b6cda70a1cf2d494116f634814d)
FetchContent_MakeAvailable(quickjs)
# Recent glibc headers preserve const on strrchr even in GNU C11 with
# _GNU_SOURCE. The pinned QuickJS keeps a read-only result in a char*.
if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_C_COMPILER_ID STREQUAL "GNU")
  target_compile_options(qjs PRIVATE -Wno-error=discarded-qualifiers)
endif()

FetchContent_Declare(stb SOURCE_SUBDIR no-subproject
  URL https://codeload.github.com/nothings/stb/zip/21866938dc8288aec83f31bb02e655a0d3847cd7
  URL_HASH SHA256=29989d2654989c2212bbecfe689c36f54a77b383d02fdf647c90ea6c1ebca396)
FetchContent_Declare(xml SOURCE_SUBDIR no-subproject
  URL https://codeload.github.com/leethomason/tinyxml2/zip/refs/tags/11.0.0
  URL_HASH SHA256=1c35b8d8a586125d5e43380fd2137abbfde645183ed1641f86c815359320412f)
FetchContent_Declare(libsass SOURCE_SUBDIR no-subproject
  URL https://codeload.github.com/sass/libsass/zip/9bb4ebcc1484dd2f3a94a0e735464993ecbae986
  URL_HASH SHA256=c1dfc63bbff07c8e4040f4edcdb438b09ab5aaac032497387e939187ee5d0a80)
FetchContent_MakeAvailable(stb xml libsass)

# ZeroErr is only used by the test executable.
if(BUILD_TESTING)
  FetchContent_Declare(zeroerr EXCLUDE_FROM_ALL
    URL https://codeload.github.com/sunxfancy/ZeroErr/zip/7f3aa7d09560220ac93a554cbd17e030a5244346
    URL_HASH SHA256=1f780988d6131e2a6e555f7ad9054bbbd487c460889519feb7b643a3160ff3aa)
  FetchContent_MakeAvailable(zeroerr)
endif()
