foreach(required_var
        QUIREWISE_SHAPING_SOURCE_DIR
        QUIREWISE_SHAPING_BINARY_DIR
        QUIREWISE_SHAPING_BUILD_TYPE
        QUIREWISE_SHAPING_GENERATOR
        QUIREWISE_SHAPING_C_COMPILER
        QUIREWISE_SHAPING_CXX_COMPILER)
    if(NOT DEFINED ${required_var} OR "${${required_var}}" STREQUAL "")
        message(FATAL_ERROR "install_consumer.cmake: ${required_var} is required")
    endif()
endforeach()

function(qws_run_checked)
    execute_process(
        COMMAND ${ARGN}
        RESULT_VARIABLE run_result
        OUTPUT_VARIABLE run_output
        ERROR_VARIABLE run_error)
    if(NOT run_result EQUAL 0)
        message(FATAL_ERROR "command failed (${run_result}): ${ARGN}\n${run_output}\n${run_error}")
    endif()
endfunction()

set(prefix "${QUIREWISE_SHAPING_BINARY_DIR}/install-consumer/prefix")
set(consumer_build "${QUIREWISE_SHAPING_BINARY_DIR}/install-consumer/build")
file(REMOVE_RECURSE "${prefix}" "${consumer_build}")
qws_run_checked("${CMAKE_COMMAND}" --install "${QUIREWISE_SHAPING_BINARY_DIR}"
    --prefix "${prefix}" --config "${QUIREWISE_SHAPING_BUILD_TYPE}")
if(NOT EXISTS "${prefix}/include/quirewise/unicode/unicode.h")
    if(NOT QUIREWISE_UNICODE_SOURCE_DIR OR NOT EXISTS "${QUIREWISE_UNICODE_SOURCE_DIR}/CMakeLists.txt")
        message(FATAL_ERROR "Unicode dependency prefix and source directory are unavailable")
    endif()
    set(unicode_build "${QUIREWISE_SHAPING_BINARY_DIR}/install-consumer/unicode-build")
    qws_run_checked("${CMAKE_COMMAND}" -S "${QUIREWISE_UNICODE_SOURCE_DIR}" -B "${unicode_build}"
        "-DCMAKE_BUILD_TYPE=${QUIREWISE_SHAPING_BUILD_TYPE}" -DBUILD_TESTING=OFF)
    qws_run_checked("${CMAKE_COMMAND}" --build "${unicode_build}"
        --config "${QUIREWISE_SHAPING_BUILD_TYPE}")
    qws_run_checked("${CMAKE_COMMAND}" --install "${unicode_build}"
        --prefix "${prefix}" --config "${QUIREWISE_SHAPING_BUILD_TYPE}")
endif()
foreach(header include/quirewise/shaping/shaping.h include/quirewise/unicode/unicode.h)
    if(NOT EXISTS "${prefix}/${header}")
        message(FATAL_ERROR "installed header is missing: ${header}")
    endif()
endforeach()
if(NOT EXISTS "${prefix}/lib/cmake/QuirewiseUnicode/QuirewiseUnicodeConfig.cmake" AND
   NOT EXISTS "${prefix}/lib64/cmake/QuirewiseUnicode/QuirewiseUnicodeConfig.cmake")
    message(FATAL_ERROR "installed dependency package config is missing")
endif()

qws_run_checked("${CMAKE_COMMAND}" -S "${QUIREWISE_SHAPING_SOURCE_DIR}/tests/install"
    -B "${consumer_build}" -G "${QUIREWISE_SHAPING_GENERATOR}"
    "-DCMAKE_BUILD_TYPE=${QUIREWISE_SHAPING_BUILD_TYPE}"
    "-DCMAKE_PREFIX_PATH=${prefix}"
    "-DCMAKE_C_COMPILER=${QUIREWISE_SHAPING_C_COMPILER}"
    "-DCMAKE_CXX_COMPILER=${QUIREWISE_SHAPING_CXX_COMPILER}")
qws_run_checked("${CMAKE_COMMAND}" --build "${consumer_build}" --config "${QUIREWISE_SHAPING_BUILD_TYPE}")

if(UNIX AND NOT APPLE AND QUIREWISE_SHAPING_EXPECT_SHARED STREQUAL "ON")
    set(ENV{LD_LIBRARY_PATH} "${prefix}/lib:${prefix}/lib64:$ENV{LD_LIBRARY_PATH}")
endif()
foreach(consumer consumer_c consumer_cpp)
    find_program(exe NAMES ${consumer}
        PATHS "${consumer_build}" "${consumer_build}/${QUIREWISE_SHAPING_BUILD_TYPE}"
        NO_DEFAULT_PATH)
    if(NOT exe)
        message(FATAL_ERROR "${consumer} binary was not produced")
    endif()
    execute_process(COMMAND "${exe}" RESULT_VARIABLE run_result
        OUTPUT_VARIABLE run_output ERROR_VARIABLE run_error OUTPUT_STRIP_TRAILING_WHITESPACE)
    if(NOT run_result EQUAL 0)
        message(FATAL_ERROR "${consumer} failed (${run_result}): ${run_output}\n${run_error}")
    endif()
    message(STATUS "${run_output}")
endforeach()
message(STATUS "Shaping installed-package consumers passed from ${prefix}")
