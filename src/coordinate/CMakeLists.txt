add_library(delta_grfx_coordinate INTERFACE)

delta_grfx_use_common(delta_grfx_coordinate INTERFACE)

target_link_libraries(delta_grfx_coordinate INTERFACE
    delta_grfx_math
)

target_sources(delta_grfx_coordinate INTERFACE
    FILE_SET HEADERS
    BASE_DIRS "${PROJECT_SOURCE_DIR}/src"
    FILES
        canvas.hpp
        ndc.hpp
        space.hpp
        texture.hpp
        transform.hpp
)
