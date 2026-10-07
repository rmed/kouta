if(KOUTA_BUILD_TESTS)
    find_package(GTest REQUIRED)
    find_package(Threads REQUIRED)

    if(NOT GTEST_FOUND)
        message("GTest was not found. Test target won't be compiled")
    else()
        enable_testing()

        if(NOT MSVC)
            set(_pthread pthread)
        endif()

        # Kouta libraries
        set(_test_libs
            "kouta_async"
            "kouta_parsing"
            "kouta_utils"
        )

        # Test sources
        set(_test_sources
            "async/dummy-component.cpp"
            "async/test-async.cpp"
            "async/test-timer.cpp"
            "parsing/test-packer.cpp"
            "parsing/test-parser.cpp"
            "utils/test-enum-set.cpp"
            "utils/test-logger-aware.cpp"
        )

        # Extra libraries
        set(_extra_libs
            ${_pthread}
        )

        if(SOCI_FOUND OR KOUTA_IGNORE_SOCI_CMAKE)
            list(APPEND _test_libs "kouta_db")

            list(APPEND _test_sources
                "db/test-migration.cpp"
                "db/test-query-builder.cpp"
                "db/test-sqlite.cpp"
            )

            if(SOCI_FOUND)
                list(APPEND _extra_libs "SOCI::SQlite3")
            else()
                list(APPEND _extra_libs "soci_sqlite3")
            endif()
        endif()

        add_executable(kouta-tests
           ${_test_sources}
        )

        target_link_libraries(kouta-tests
            PUBLIC
                gmock
                gtest_main
                gtest
                ${_extra_libs}
                ${_test_libs}
        )

        gtest_discover_tests(kouta-tests)
    endif()
endif()
