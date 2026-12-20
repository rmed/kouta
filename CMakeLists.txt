cmake_minimum_required(VERSION 3.18)

project(kouta
    VERSION 1.0.0
    DESCRIPTION "A small framework with reusable elements and components."
    HOMEPAGE_URL "https://github.com/rmed/kouta"
    LANGUAGES C CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(GNUInstallDirs)

# Options
option(KOUTA_BUILD_TESTS "Enable compilation of tests" OFF)
option(KOUTA_IGNORE_SOCI_CMAKE "Ignore the CMake helper when attempting to find SOCI and hope for the best" ON)

# Third-party module versions required
set(SOCI_MIN_VERSION "4.0.3")
# First SOCI release providing backend-agnostic error accessors on soci::soci_error
set(SOCI_GENERIC_ERROR_API_VERSION "4.1.1")

# Paths
set(_kouta_include_dir "${PROJECT_SOURCE_DIR}/include")
set(_kouta_src_dir "${PROJECT_SOURCE_DIR}/src")
set(_kouta_third_party_dir "${PROJECT_SOURCE_DIR}/third-party")

include_directories(${_kouta_include_dir})

# Kouta callback library
add_library(kouta_callback
    INTERFACE
        "${_kouta_include_dir}/kouta/callback/abstract-callback.hpp"
        "${_kouta_include_dir}/kouta/callback/callback-list.hpp"
        "${_kouta_include_dir}/kouta/callback/direct-callback.hpp"
        "${_kouta_include_dir}/kouta/callback/null-callback.hpp"
)

add_library("kouta::callback" ALIAS kouta_callback)
target_include_directories(kouta_callback
    INTERFACE
        ${_kouta_include_dir}
)

# Kouta utils library
add_library(kouta_utils
    SHARED
        "${_kouta_src_dir}/utils/logger-aware.cpp"
)

add_library("kouta::utils" ALIAS kouta_utils)
target_include_directories(kouta_utils
    PUBLIC
        ${_kouta_include_dir}
)

# Kouta async library
#
# Requires:
#
# - asio
add_library(kouta_async
    SHARED
        "${_kouta_src_dir}/async/component.cpp"
        "${_kouta_src_dir}/async/context.cpp"
        "${_kouta_src_dir}/async/root.cpp"
        "${_kouta_src_dir}/async/timer.cpp"
)

add_library("kouta::async" ALIAS kouta_async)

target_include_directories(kouta_async
    PUBLIC
        ${_kouta_include_dir}

    PRIVATE
        "${_kouta_third_party_dir}/asio/include"
)

target_link_libraries(kouta_async PUBLIC kouta_callback)

# Kouta database library
#
# Requires:
#
# - SOCI 4
find_package(SOCI ${SOCI_MIN_VERSION})

# Determine the SOCI version for compatibility handling in the SQLite backend error handler. SOCI versions before
# 4.1.1 do not provide the backend-agnostic error accessors on soci::soci_error, so the SQLite handler must inspect
# soci::sqlite3_soci_error directly and link against the SOCI SQLite backend. Newer versions do not require it.
set(_kouta_soci_needs_sqlite_backend OFF)
set(_kouta_soci_version "")
if(SOCI_FOUND AND DEFINED SOCI_VERSION)
    set(_kouta_soci_version "${SOCI_VERSION}")
endif()
if(NOT _kouta_soci_version)
    find_path(_kouta_soci_include_dir
        NAMES soci/version.h
        HINTS ${SOCI_INCLUDE_DIRS} ${SOCI_INCLUDE_DIR}
    )
    if(_kouta_soci_include_dir)
        file(STRINGS "${_kouta_soci_include_dir}/soci/version.h" _kouta_soci_version_line
            REGEX "^#define[ \t]+SOCI_VERSION[ \t]+[0-9]+")
        string(REGEX MATCH "[0-9]+" _kouta_soci_version "${_kouta_soci_version_line}")
    endif()
endif()

if(_kouta_soci_version MATCHES "^[0-9]+$")
    if(_kouta_soci_version LESS 400101)
        set(_kouta_soci_needs_sqlite_backend ON)
    endif()
elseif(_kouta_soci_version)
    if(_kouta_soci_version VERSION_LESS "${SOCI_GENERIC_ERROR_API_VERSION}")
        set(_kouta_soci_needs_sqlite_backend ON)
    endif()
else()
    message(WARNING "Could not determine SOCI version; the SQLite error handler may require linking the SOCI SQLite backend manually")
endif()

if(SOCI_FOUND OR KOUTA_IGNORE_SOCI_CMAKE)
    add_library(kouta_db
        SHARED
            "${_kouta_src_dir}/db/abstract-adapter.cpp"
            "${_kouta_src_dir}/db/client.cpp"
            "${_kouta_src_dir}/db/migration/migration-manager.cpp"
            "${_kouta_src_dir}/db/migration/abstract-version.cpp"
            "${_kouta_src_dir}/db/query/query-builder.cpp"
            "${_kouta_src_dir}/db/query/where-builder.cpp"
            "${_kouta_src_dir}/db/query/condition-group.cpp"
    )

    add_library("kouta::db" ALIAS kouta_db)

    target_include_directories(kouta_db
        PUBLIC
            ${_kouta_include_dir}
    )

    # Prefer linking against CMake target if possible
    if (SOCI_FOUND)
        target_link_libraries(kouta_db
            SOCI::Core
        )
    else()
        target_link_libraries(kouta_db
            soci_core
        )
    endif()

    # Separate SQLite backend error handler library.
    #
    # It lives in its own target to keep `kouta_db` independent from the SOCI SQLite backend. On SOCI < 4.1.1 the
    # handler requires the SQLite backend for compatibility; on newer versions it only uses SOCI core.
    add_library(kouta_db_sqlite
        SHARED
            "${_kouta_src_dir}/db/error/sqlite.cpp"
    )

    add_library("kouta::db::sqlite" ALIAS kouta_db_sqlite)

    target_include_directories(kouta_db_sqlite
        PUBLIC
            ${_kouta_include_dir}
    )

    target_link_libraries(kouta_db_sqlite
        PUBLIC
            kouta_db
            kouta_utils
    )

    if(_kouta_soci_needs_sqlite_backend)
        if(SOCI_FOUND)
            if(TARGET SOCI::SQLite3)
                target_link_libraries(kouta_db_sqlite
                    PRIVATE
                        SOCI::SQLite3
                )
            elseif(TARGET SOCI::sqlite3)
                target_link_libraries(kouta_db_sqlite
                    PRIVATE
                        SOCI::sqlite3
                )
            else()
                message(WARNING "Could not find a SOCI SQLite3 CMake target; attempting to link soci_sqlite3 directly")
                target_link_libraries(kouta_db_sqlite
                    PRIVATE
                        soci_sqlite3
                )
            endif()
        else()
            target_link_libraries(kouta_db_sqlite
                PRIVATE
                    soci_sqlite3
            )
        endif()
    endif()
endif()

# Kouta binary parsing library
#
# Requires:
#
# - boost/endian
# - boost/config (required by endian)
add_library(kouta_parsing
    SHARED
        "${_kouta_src_dir}/parsing/packer.cpp"
        "${_kouta_src_dir}/parsing/parser.cpp"
)

add_library("kouta::parsing" ALIAS kouta_parsing)

target_include_directories(kouta_parsing
    PUBLIC
        ${_kouta_include_dir}

    PRIVATE
        "${_kouta_third_party_dir}/boost-endian/include"
        "${_kouta_third_party_dir}/boost-config/include"
)


# Tests
add_subdirectory(tests)
