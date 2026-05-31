delta_grfx_add_example(
    delta_grfx_demo_minimal
    minimal/main.cpp
    LIBS
        delta_grfx_engine
)

set_target_properties(delta_grfx_demo_minimal PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/demos"
)

delta_grfx_use_common(delta_grfx_demo_minimal PRIVATE)
