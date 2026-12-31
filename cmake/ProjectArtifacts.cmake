
include_guard(GLOBAL)

include(GNUInstallDirs)

# ---------------------------------------------------------------------------
# Installation directories
# ---------------------------------------------------------------------------

# Use a build-local installation prefix when one wasn't explicitly provided.
if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
    set(CMAKE_INSTALL_PREFIX "${CMAKE_BINARY_DIR}/artifacts"
        CACHE PATH "Project artifact installation directory" FORCE
    )
endif()

set(PM_ARTIFACTS_DIR "${CMAKE_INSTALL_PREFIX}")

set(PM_BIN_DIR     "${CMAKE_INSTALL_BINDIR}")
set(PM_LIB_DIR     "${CMAKE_INSTALL_LIBDIR}")
set(PM_INCLUDE_DIR "${CMAKE_INSTALL_INCLUDEDIR}")
set(PM_TESTS_DIR   "tests")

set(PM_TEST_ARTIFACTS_DIR
    "${PM_ARTIFACTS_DIR}/${PM_TESTS_DIR}"
)

# ---------------------------------------------------------------------------
# Install a regular target
# ---------------------------------------------------------------------------

function(_pm_install_target target)
    if(NOT TARGET "${target}")
        message(FATAL_ERROR
            "_pm_install_target: '${target}' is not a CMake target"
        )
    endif()

    get_target_property(target_type "${target}" TYPE)

    if(target_type STREQUAL "EXECUTABLE")
        install(TARGETS "${target}"
            RUNTIME DESTINATION "${PM_BIN_DIR}"
        )

    elseif(target_type STREQUAL "SHARED_LIBRARY"
        OR target_type STREQUAL "MODULE_LIBRARY"
        OR target_type STREQUAL "STATIC_LIBRARY")

        install(TARGETS "${target}"
            RUNTIME DESTINATION "${PM_BIN_DIR}"
            LIBRARY DESTINATION "${PM_LIB_DIR}"
            ARCHIVE DESTINATION "${PM_LIB_DIR}"
        )

    else()
        message(FATAL_ERROR
            "_pm_install_target: unsupported target type "
            "'${target_type}' for '${target}'"
        )
    endif()
endfunction()

# ---------------------------------------------------------------------------
# Define a test
#
# The test executable is installed into:
#   artifacts/tests/<target>/
#
# CTest executes the installed executable with that directory as its
# working directory.
# ---------------------------------------------------------------------------

function(_pm_configure_test target)
    if(NOT TARGET "${target}")
        message(FATAL_ERROR
            "_pm_configure_test: '${target}' is not a CMake target"
        )
    endif()

    get_target_property(target_type "${target}" TYPE)

    if(NOT target_type STREQUAL "EXECUTABLE")
        message(FATAL_ERROR
            "_pm_configure_test: '${target}' must be an executable target"
        )
    endif()

    set(test_dir "${PM_TESTS_DIR}/${target}")
    set(test_artifact_dir
        "${PM_TEST_ARTIFACTS_DIR}/${target}"
    )

    # Install all executable-side files into the test's own directory.
    install(TARGETS "${target}"
        RUNTIME DESTINATION "${test_dir}"
        LIBRARY DESTINATION "${test_dir}"
        ARCHIVE DESTINATION "${test_dir}"
    )

    # Expose the directory through a target property.
    set_property(TARGET "${target}"
        PROPERTY PM_TEST_ARTIFACT_DIR "${test_artifact_dir}"
    )

    add_test(
        NAME "${target}"
        COMMAND "$<TARGET_FILE:${target}>"
    )

    set_tests_properties("${target}" PROPERTIES
        WORKING_DIRECTORY
            "${test_artifact_dir}"

        ENVIRONMENT
            "QT_QPA_PLATFORM=offscreen;QT_STYLE_OVERRIDE=Fusion;QT_SCALE_FACTOR=1"
    )

endfunction()
