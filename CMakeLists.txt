# =============================================================================
# yas - ncurses file browser
# CMake build (Linux and Windows/MinGW)
# =============================================================================

cmake_minimum_required(VERSION 3.16)
project(yas C)

# Version : priorité à YAS_VERSION_OVERRIDE (tag du workflow), sinon git describe.
set(YAS_VERSION_OVERRIDE "" CACHE STRING "Version forcee (ex: v1.0.42); sinon git describe")
if(YAS_VERSION_OVERRIDE)
    set(YAS_VERSION "${YAS_VERSION_OVERRIDE}")
else()
    execute_process(
        COMMAND git describe --tags --abbrev=0
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
        OUTPUT_VARIABLE YAS_VERSION
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_QUIET
    )
endif()
# Enlever le préfixe 'v' si présent (ex: v1.0.39 -> 1.0.39)
if(YAS_VERSION MATCHES "^v")
    string(REGEX REPLACE "^v" "" YAS_VERSION "${YAS_VERSION}")
endif()
if(NOT YAS_VERSION)
    set(YAS_VERSION "1.0.0")
endif()

# Générer version.h depuis version.h.in
configure_file(
    ${CMAKE_SOURCE_DIR}/include/version.h.in
    ${CMAKE_BINARY_DIR}/version.h
    @ONLY
)

enable_testing()

add_compile_options(-Wall -Wextra)

option(ENABLE_COVERAGE  "Enable gcov coverage" OFF)
option(ENABLE_SANITIZE  "Enable ASan/UBSan" OFF)

if(ENABLE_COVERAGE)
    add_compile_options(--coverage)
    add_link_options(--coverage)
endif()

if(ENABLE_SANITIZE)
    add_compile_options(-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer -O1 -g)
    add_link_options(-fsanitize=address,undefined)
endif()

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# POSIX availability macros used by the sources (PATH_MAX, localtime_r, etc.).
add_compile_definitions(_DEFAULT_SOURCE _POSIX_C_SOURCE=200809L _GNU_SOURCE)
if(WIN32)
    add_compile_definitions(_WIN32)
endif()

find_package(PkgConfig REQUIRED)
pkg_check_modules(NCURSES REQUIRED IMPORTED_TARGET ncursesw)

set(YAS_SOURCES
    src/main.c
    src/app.c
    src/banner.c
    src/content_view.c
    src/cwd.c
    src/entry.c
    src/files_view.c
    src/help_view.c
    src/info_view.c
    src/keyconf.c
    src/keymap.c
    src/layout.c
    src/platform.c
    src/status.c
    src/util.c
    src/view.c
)

# Core sources without ncurses dependency, reused by the unit tests.
set(YAS_CORE_SOURCES
    src/util.c
    src/layout.c
    src/entry.c
    src/keymap.c
    src/cwd.c
    src/keyconf.c
    src/platform.c
)

# UI sources with ncurses dependency, compiled with the stub for tests.
set(YAS_UI_SOURCES
    src/view.c
    src/banner.c
    src/status.c
    src/files_view.c
    src/info_view.c
    src/content_view.c
    src/help_view.c
)

# Tests requiring the ncurses stub (ncurses modules).
set(YAS_STUB_TEST_NAMES
    test_view
    test_banner
    test_status
    test_files_view
    test_info_view
    test_content_view
    test_help_view
    test_app
    test_utf8_console
)

add_executable(yas ${YAS_SOURCES})
target_include_directories(yas PRIVATE include ${CMAKE_BINARY_DIR})
target_link_libraries(yas PRIVATE PkgConfig::NCURSES)
# rpath $ORIGIN pour que le paquetage Linux embarque ses lib ncurses/tinfo.
target_link_options(yas PRIVATE "-Wl,-rpath,\$ORIGIN")

# Stub ncurses library (remplace les appels ncurses réels par des doubles sans terminal).
add_library(ncurses_stub STATIC tests/support/ncurses_stub.c)
target_include_directories(ncurses_stub PUBLIC tests/support)

file(GLOB TEST_SOURCES CONFIGURE_DEPENDS "tests/test_*.c")
foreach(TEST_SRC ${TEST_SOURCES})
    get_filename_component(TEST_NAME ${TEST_SRC} NAME_WE)

    add_executable(${TEST_NAME} ${TEST_SRC} ${YAS_CORE_SOURCES})
    target_include_directories(${TEST_NAME} PRIVATE include ${CMAKE_BINARY_DIR} tests/support)

    list(FIND YAS_STUB_TEST_NAMES ${TEST_NAME} stub_idx)

    if(NOT stub_idx EQUAL -1)
        # Compiler les sources UI avec le stub ncurses pour les tests d'affichage.
        foreach(ui_src ${YAS_UI_SOURCES})
            target_sources(${TEST_NAME} PRIVATE ${ui_src})
        endforeach()
        if(TEST_NAME STREQUAL "test_app")
            target_sources(${TEST_NAME} PRIVATE src/app.c)
        endif()
        target_link_libraries(${TEST_NAME} PRIVATE ncurses_stub)
        target_include_directories(${TEST_NAME} PRIVATE
            tests/support/stub_ncurses
            BEFORE
            include
            tests/support
        )
    endif()

    if((TEST_NAME STREQUAL "test_entry" OR TEST_NAME STREQUAL "test_app") AND NOT WIN32)
        target_sources(${TEST_NAME} PRIVATE tests/support/realloc_fail.c)
        target_link_options(${TEST_NAME} PRIVATE -Wl,--wrap=realloc)
        target_compile_definitions(${TEST_NAME} PRIVATE YAS_REALLOC_WRAP_TEST)
    endif()

    if(TEST_NAME STREQUAL "test_main")
        target_sources(${TEST_NAME} PRIVATE src/main.c)
        target_compile_definitions(${TEST_NAME} PRIVATE YAS_TEST_BUILD)
    endif()

    add_test(NAME ${TEST_NAME} COMMAND ${TEST_NAME})
endforeach()

# test_app est POSIX-only : l'ignorer sur Windows plutôt que de réussir à tort.
if(WIN32)
    set_tests_properties(test_app PROPERTIES SKIP_RETURN_CODE 77)
endif()
