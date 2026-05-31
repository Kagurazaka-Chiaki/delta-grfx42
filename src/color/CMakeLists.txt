add_library(delta_grfx_color INTERFACE)

delta_grfx_use_common(delta_grfx_color INTERFACE)

target_link_libraries(delta_grfx_color INTERFACE
    delta_grfx_math
)

target_sources(delta_grfx_color INTERFACE
    FILE_SET HEADERS
    BASE_DIRS "${PROJECT_SOURCE_DIR}/src"
    FILES
        color.hpp
        constants.hpp
        encoding.hpp
        packed.hpp
        rgba.hpp
        srgb_transfer.hpp
)
