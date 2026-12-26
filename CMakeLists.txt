cmake_minimum_required(VERSION 3.21)
project(QuirewiseShaping VERSION 0.1.0 LANGUAGES C)

# Quirewise Shaping: allocation-free cluster run ordering (bidi subset and
# Indic pre-base vowel reorder). Depends only on Quirewise::Unicode.
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)
include(CTest)

option(QUIREWISE_SHAPING_BUILD_SHARED "Build quirewise_shaping as a shared library" OFF)
option(QUIREWISE_SHAPING_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)
option(QUIREWISE_SHAPING_BUILD_EXAMPLES "Build example programs" OFF)
set(QUIREWISE_UNICODE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../quirewise-unicode"
    CACHE PATH "Source directory of Quirewise::Unicode when no installed target is found")

find_package(QuirewiseUnicode CONFIG QUIET)
if(NOT TARGET Quirewise::Unicode)
    if(NOT EXISTS "${QUIREWISE_UNICODE_SOURCE_DIR}/CMakeLists.txt")
        message(FATAL_ERROR "Quirewise::Unicode not found; set QUIREWISE_UNICODE_SOURCE_DIR")
    endif()
    set(BUILD_TESTING_SAVED ${BUILD_TESTING})
    set(BUILD_TESTING OFF CACHE BOOL "" FORCE)
    add_subdirectory("${QUIREWISE_UNICODE_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/_deps/quirewise-unicode" EXCLUDE_FROM_ALL)
    set(BUILD_TESTING ${BUILD_TESTING_SAVED} CACHE BOOL "" FORCE)
endif()

if(QUIREWISE_SHAPING_BUILD_SHARED)
    set(QWS_LIBRARY_TYPE SHARED)
else()
    set(QWS_LIBRARY_TYPE STATIC)
endif()

add_library(quirewise_shaping ${QWS_LIBRARY_TYPE} src/shaping.c)
add_library(Quirewise::Shaping ALIAS quirewise_shaping)
set_target_properties(quirewise_shaping PROPERTIES
    EXPORT_NAME Shaping
    OUTPUT_NAME quirewise_shaping
    POSITION_INDEPENDENT_CODE ON
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF)
target_include_directories(quirewise_shaping
    PUBLIC
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
        "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>")
target_link_libraries(quirewise_shaping PUBLIC Quirewise::Unicode)

if(QUIREWISE_SHAPING_BUILD_SHARED)
    target_compile_definitions(quirewise_shaping
        PRIVATE QUIREWISE_SHAPING_EXPORTS
        PUBLIC QUIREWISE_SHAPING_SHARED)
    if(NOT WIN32)
        set_target_properties(quirewise_shaping PROPERTIES
            C_VISIBILITY_PRESET hidden
            VISIBILITY_INLINES_HIDDEN ON)
    endif()
    if(UNIX AND NOT APPLE)
        # When Unicode is supplied as a static archive, its qwu_* symbols are
        # an implementation detail of this shared API, not exported surface.
        target_link_options(quirewise_shaping PRIVATE "-Wl,--exclude-libs,ALL")
    endif()
endif()
if(NOT WIN32 AND NOT MSVC)
    target_link_libraries(quirewise_shaping PUBLIC m)
endif()

function(qws_apply_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4)
        if(QUIREWISE_SHAPING_WARNINGS_AS_ERRORS)
            target_compile_options(${target} PRIVATE /WX)
        endif()
    else()
        target_compile_options(${target} PRIVATE
            -Wall -Wextra -Wpedantic -Wshadow
            -Wstrict-prototypes -Wmissing-prototypes -Wconversion -Wsign-conversion)
        if(QUIREWISE_SHAPING_WARNINGS_AS_ERRORS)
            target_compile_options(${target} PRIVATE -Werror)
        endif()
    endif()
endfunction()
qws_apply_warnings(quirewise_shaping)

install(TARGETS quirewise_shaping EXPORT QuirewiseShapingTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(FILES include/quirewise/shaping/shaping.h
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/quirewise/shaping)
install(EXPORT QuirewiseShapingTargets
    NAMESPACE Quirewise::
    FILE QuirewiseShapingTargets.cmake
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/QuirewiseShaping)
configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/QuirewiseShapingConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/QuirewiseShapingConfig.cmake"
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/QuirewiseShaping)
write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/QuirewiseShapingConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion)
install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/QuirewiseShapingConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/QuirewiseShapingConfigVersion.cmake"
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/QuirewiseShaping)
install(FILES README.md CHANGELOG.md VERSION LICENSE DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/doc/quirewise-shaping)
install(DIRECTORY docs/ DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/doc/quirewise-shaping)

if(BUILD_TESTING)
    function(qws_test name source)
        add_executable(${name} ${source})
        target_link_libraries(${name} PRIVATE Quirewise::Shaping)
        qws_apply_warnings(${name})
        add_test(NAME ${name} COMMAND ${name})
    endfunction()
    qws_test(quirewise_shaping_test tests/shaping_test.c)

    include(CheckLanguage)
    check_language(CXX)
    if(CMAKE_CXX_COMPILER)
        enable_language(CXX)
        add_executable(quirewise_shaping_cpp_test tests/cpp_test.cpp)
        target_compile_features(quirewise_shaping_cpp_test PRIVATE cxx_std_11)
        target_link_libraries(quirewise_shaping_cpp_test PRIVATE Quirewise::Shaping)
        add_test(NAME quirewise_shaping_cpp_test COMMAND quirewise_shaping_cpp_test)
        if(CMAKE_BUILD_TYPE)
            set(QWS_CTEST_BUILD_TYPE "${CMAKE_BUILD_TYPE}")
        else()
            set(QWS_CTEST_BUILD_TYPE "Debug")
        endif()
        add_test(NAME quirewise_shaping_install_consumer
            COMMAND ${CMAKE_COMMAND}
                "-DQUIREWISE_SHAPING_SOURCE_DIR=${CMAKE_CURRENT_SOURCE_DIR}"
                "-DQUIREWISE_SHAPING_BINARY_DIR=${CMAKE_CURRENT_BINARY_DIR}"
                "-DQUIREWISE_SHAPING_BUILD_TYPE=${QWS_CTEST_BUILD_TYPE}"
                "-DQUIREWISE_SHAPING_GENERATOR=${CMAKE_GENERATOR}"
                "-DQUIREWISE_SHAPING_C_COMPILER=${CMAKE_C_COMPILER}"
                "-DQUIREWISE_SHAPING_CXX_COMPILER=${CMAKE_CXX_COMPILER}"
                "-DQUIREWISE_SHAPING_EXPECT_SHARED=${QUIREWISE_SHAPING_BUILD_SHARED}"
                "-DQUIREWISE_UNICODE_SOURCE_DIR=${QUIREWISE_UNICODE_SOURCE_DIR}"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/install_consumer.cmake")
        set_tests_properties(quirewise_shaping_install_consumer PROPERTIES RUN_SERIAL TRUE)
    endif()
endif()

if(QUIREWISE_SHAPING_BUILD_EXAMPLES)
    add_executable(quirewise_shaping_quickstart examples/quickstart.c)
    target_link_libraries(quirewise_shaping_quickstart PRIVATE Quirewise::Shaping)
    qws_apply_warnings(quirewise_shaping_quickstart)
endif()
