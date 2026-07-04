add_library(delta_grfx_camera STATIC
    projection_policy.cpp
)

delta_grfx_use_common(delta_grfx_camera PUBLIC)

target_link_libraries(delta_grfx_camera PUBLIC
    delta_grfx_core
    delta_grfx_geometry
    delta_grfx_math
)

target_sources(delta_grfx_camera PUBLIC
    FILE_SET HEADERS
    BASE_DIRS "${PROJECT_SOURCE_DIR}/src"
    FILES
        camera.hpp
        framing.hpp
        projection_policy.hpp
        projection.hpp
        reflection.hpp
        rig.hpp
        rig_context.hpp
        rigs/free_look_rig.hpp
        rigs/orbit_rig.hpp
        rigs/trackball_rig.hpp
        view.hpp
)
