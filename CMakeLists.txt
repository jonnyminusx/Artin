cmake_minimum_required(VERSION 3.28)

project(Artin VERSION 0.0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)
set(CMAKE_VISIBILITY_INLINES_HIDDEN ON)

set(JAPE_SOURCE_DIR "" CACHE PATH "Path to a local Jape engine checkout (default: pinned tag)")
option(ENABLE_SANITIZERS "Build tests with ASan and UBSan" OFF)

if (CMAKE_SYSTEM_NAME STREQUAL "WASI")
    add_compile_options(-fno-exceptions)
    set(ARTIN_IS_WASM ON)
endif ()

# ─── Dependencies ─────────────────────────────────────────────────────────────
include(FetchContent)

if (JAPE_SOURCE_DIR)
    add_subdirectory("${JAPE_SOURCE_DIR}" "${CMAKE_BINARY_DIR}/jape" EXCLUDE_FROM_ALL)
else ()
    FetchContent_Declare(
        Jape
        GIT_REPOSITORY https://github.com/jonnyminusx/Jape.git
        GIT_TAG 0.1.2
        EXCLUDE_FROM_ALL
    )
    FetchContent_MakeAvailable(Jape)
endif ()

FetchContent_Declare(
    clap
    GIT_REPOSITORY https://github.com/free-audio/clap.git
    GIT_TAG 1.2.10
)
FetchContent_MakeAvailable(clap)

FetchContent_Declare(
    clap-helpers
    GIT_REPOSITORY https://github.com/free-audio/clap-helpers.git
    GIT_TAG a380c978f429103e08afc1d17e9efbf3e3c96ee2
)
FetchContent_MakeAvailable(clap-helpers)

FetchContent_Declare(
    choc
    GIT_REPOSITORY https://github.com/Tracktion/choc.git
    GIT_TAG 80dac825ed75fc0d44dfe5cf79439f7b5344cbb4
)
FetchContent_MakeAvailable(choc)

# ─── Artin sources ────────────────────────────────────────────────────────────
file(GLOB_RECURSE SEQUENCE_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/sequence/*.cpp")
file(GLOB_RECURSE BRAID_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/braid/*.cpp")
list(FILTER BRAID_SOURCES EXCLUDE REGEX "/test/")
file(GLOB_RECURSE PLUGIN_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/plugin/*.cpp")

# ─── UI (Vite single-file build embedded into the module) ─────────────────────
set(UI_DIR "${CMAKE_CURRENT_SOURCE_DIR}/ui")
set(UI_HTML "${UI_DIR}/dist/index.html")
set(UI_EMBEDDED_CPP "${CMAKE_BINARY_DIR}/generated/UiResources.cpp")

file(GLOB_RECURSE UI_SOURCES CONFIGURE_DEPENDS "${UI_DIR}/src/*")

add_custom_command(
    OUTPUT "${UI_HTML}"
    COMMAND npm run build
    WORKING_DIRECTORY "${UI_DIR}"
    DEPENDS ${UI_SOURCES}
        "${UI_DIR}/index.html"
        "${UI_DIR}/vite.config.ts"
        "${UI_DIR}/tsconfig.json"
        "${UI_DIR}/package.json"
    COMMENT "Building UI..."
    VERBATIM
)

add_custom_command(
    OUTPUT "${UI_EMBEDDED_CPP}"
    COMMAND ${CMAKE_COMMAND} -DINPUT=${UI_HTML} -DOUTPUT=${UI_EMBEDDED_CPP} -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/EmbedFile.cmake"
    DEPENDS "${UI_HTML}" "${CMAKE_CURRENT_SOURCE_DIR}/cmake/EmbedFile.cmake"
    COMMENT "Embedding UI..."
    VERBATIM
)

# ─── Plugin ───────────────────────────────────────────────────────────────────
set(ARTIN_SOURCES
    ${BRAID_SOURCES}
    ${PLUGIN_SOURCES}
    ${UI_EMBEDDED_CPP}
)

if (ARTIN_IS_WASM)
    set(ARTIN_TARGET artin_wclap)
    add_executable(${ARTIN_TARGET} ${ARTIN_SOURCES})
    target_link_libraries(${ARTIN_TARGET} PRIVATE clap clap-helpers)
    set_target_properties(${ARTIN_TARGET} PROPERTIES OUTPUT_NAME artin SUFFIX ".wclap.wasm")
    target_link_options(${ARTIN_TARGET} PRIVATE
        -mexec-model=reactor
        -Wl,--max-memory=2147483648,--export-table,--growable-table,--export=malloc,--export=clap_entry
    )
else ()
    set(ARTIN_TARGET artin_clap)
    add_library(${ARTIN_TARGET} MODULE ${ARTIN_SOURCES})
    target_link_libraries(${ARTIN_TARGET} PRIVATE clap clap-helpers choc)
    set_target_properties(${ARTIN_TARGET} PROPERTIES OUTPUT_NAME artin PREFIX "" SUFFIX ".clap")

    if (APPLE)
        find_library(WEBKIT_FRAMEWORK WebKit REQUIRED)
        target_link_libraries(${ARTIN_TARGET} PRIVATE objc "${WEBKIT_FRAMEWORK}")
    endif ()
endif ()

target_include_directories(${ARTIN_TARGET} PRIVATE src)

include(CTest)
if (BUILD_TESTING AND NOT ARTIN_IS_WASM)
    FetchContent_Declare(
        doctest
        GIT_REPOSITORY https://github.com/doctest/doctest.git
        GIT_TAG v2.5.3
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(doctest)
    FetchContent_GetProperties(doctest SOURCE_DIR ARTIN_DOCTEST_SOURCE_DIR)

    add_executable(BraidTests
        src/braid/test/ArrangementTest.cpp
        src/braid/test/CrossingTest.cpp
        src/braid/test/WordTest.cpp
        src/braid/Word.cpp
        src/braid/Arrangement.cpp
    )
    target_include_directories(BraidTests PRIVATE src)
    target_link_libraries(BraidTests PRIVATE doctest::doctest_with_main)

    if (ENABLE_SANITIZERS)
        set(kSanitizerFlags -fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all)
        target_compile_options(BraidTests PRIVATE ${kSanitizerFlags})
        target_link_options(BraidTests PRIVATE -fsanitize=address,undefined)
    endif()

    include("${ARTIN_DOCTEST_SOURCE_DIR}/scripts/cmake/doctest.cmake")
    doctest_discover_tests(BraidTests)

    add_custom_target(check
        COMMAND "${CMAKE_CTEST_COMMAND}" --output-on-failure
        DEPENDS BraidTests
        WORKING_DIRECTORY "${CMAKE_BINARY_DIR}"
        USES_TERMINAL
        VERBATIM
    )
endif()