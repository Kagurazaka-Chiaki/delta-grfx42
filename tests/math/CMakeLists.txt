delta_grfx_add_test_suite(delta_grfx_math_tests
    axis_tests.cpp
    complex_tests.cpp
    hard_tests.cpp
    householder_tests.cpp
    mat_tests.cpp
    mat2_tests.cpp
    mat3_tests.cpp
    mat4_tests.cpp
    polar_tests.cpp
    quat_tests.cpp
    scalar_tests.cpp
    se3_tests.cpp
    so3_tests.cpp
    svd_tests.cpp
    transform_tests.cpp
    vec_n_tests.cpp
    vec_tests.cpp
    vec2_tests.cpp
    vec3_tests.cpp
    vec3_ops_tests.cpp
    vec4_tests.cpp
)

target_link_libraries(delta_grfx_math_tests PRIVATE
    delta_grfx_math
)

add_executable(delta_grfx_math_oracle_dump
    oracle_dump.cpp
)

target_link_libraries(delta_grfx_math_oracle_dump PRIVATE
    delta_project_options
    delta_project_headers
    delta_grfx_math
)

find_package(Python3 COMPONENTS Interpreter QUIET)
if(Python3_Interpreter_FOUND)
    set(DELTA_GRFX_PYTHON_EXECUTABLE "${Python3_EXECUTABLE}")
else()
    set(DELTA_GRFX_PYTHON_EXECUTABLE python)
endif()

add_test(
    NAME delta_grfx_math_numpy_oracle
    COMMAND
        "${DELTA_GRFX_PYTHON_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/numpy_oracle_tests.py"
        "$<TARGET_FILE:delta_grfx_math_oracle_dump>"
)
