add_library(delta_grfx_geometry INTERFACE)

delta_grfx_use_common(delta_grfx_geometry INTERFACE)

target_link_libraries(delta_grfx_geometry INTERFACE
    delta_grfx_math
)

target_sources(delta_grfx_geometry INTERFACE
    FILE_SET HEADERS
    BASE_DIRS "${PROJECT_SOURCE_DIR}/src"
    FILES
        concepts.hpp
        frustum.hpp
        geometry.hpp
        plane.hpp
        plane_ops.hpp
        point.hpp
        point_ops.hpp
        polygon.hpp
        polygon_ops.hpp
        segment.hpp
        triangle.hpp
        triangle_ops.hpp
)
