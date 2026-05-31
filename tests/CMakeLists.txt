include("${PROJECT_SOURCE_DIR}/src/feature/features.cmake")

function(delta_grfx_add_test_suite target_name)
    add_executable(${target_name}
        test_main.cpp
        ${ARGN}
    )

    target_link_libraries(${target_name} PRIVATE
        delta_project_options
        delta_project_headers
        ${DELTA_GRFX_DOCTEST_TARGET}
    )

    add_test(NAME ${target_name} COMMAND ${target_name})
endfunction()

delta_grfx_add_test_suite(delta_grfx_core_tests
    core/float16_tests.cpp
    core/hash_tests.cpp
    core/logger_tests.cpp
    core/reflection_tests.cpp
    core/result_tests.cpp
    core/subprocess_tests.cpp
    core/type_id_tests.cpp
)

target_link_libraries(delta_grfx_core_tests PRIVATE
    delta_grfx_core
    delta_grfx_math
)

target_compile_definitions(delta_grfx_core_tests PRIVATE
    DELTA_GRFX_CMAKE_COMMAND="${CMAKE_COMMAND}"
)

delta_grfx_add_test_suite(delta_grfx_asset_tests
    "${PROJECT_SOURCE_DIR}/src/editor/imgui/content_browser/content_browser_types.cpp"
    asset/asset_subsystem_tests.cpp
    asset/asset_server_directory_tests.cpp
    asset/asset_server_tests.cpp
    asset/asset_uri_tests.cpp
    asset/content_browser_asset_tests.cpp
    asset/gltf/gltf_document_tests.cpp
    asset/gltf/gltf_fact_importer_tests.cpp
    asset/gltf/static_mesh_cook_tests.cpp
    asset/model/model_address_tests.cpp
    asset/model/model_bounds_tests.cpp
    asset/model/model_diagnostic_tests.cpp
    asset/model/model_fact_graph_tests.cpp
    asset/model/model_product_cache_tests.cpp
    asset/mesh/obj_importer_tests.cpp
    asset/mesh/static_mesh_loader_tests.cpp
    asset/mesh/static_mesh_bounds_tests.cpp
    asset/material/material_asset_tests.cpp
    asset/mesh/static_mesh_asset_tests.cpp
    asset/reload_tracker_tests.cpp
    asset/source/source_uri_tests.cpp
    asset/texture/texture_loader_tests.cpp
    asset/image_pixel_format_tests.cpp
)

target_link_libraries(delta_grfx_asset_tests PRIVATE
    delta_grfx_engine
)

target_compile_definitions(delta_grfx_asset_tests PRIVATE
    DELTA_GRFX_CONTENT_DIR="${PROJECT_SOURCE_DIR}/content"
)

delta_grfx_add_test_suite(delta_grfx_camera_tests
    "${PROJECT_SOURCE_DIR}/src/camera/projection_edit.cpp"
    camera/camera_tests.cpp
    camera/framing_tests.cpp
    camera/camera_rig_tests.cpp
)

target_link_libraries(delta_grfx_camera_tests PRIVATE
    delta_grfx_camera
)

delta_grfx_add_test_suite(delta_grfx_color_tests
    color/color_tests.cpp
)

target_link_libraries(delta_grfx_color_tests PRIVATE
    delta_grfx_color
)

delta_grfx_add_test_suite(delta_grfx_engine_tests
    engine/console_tests.cpp
    engine/application_tests.cpp
    engine/editor_property_schema_tests.cpp
    engine/editor_schema_registry_tests.cpp
    engine/editor_schema_access_tests.cpp
    engine/editor_console_session_tests.cpp
    engine/editor_property_handle_tests.cpp
    engine/editor_selection_tests.cpp
    engine/editor_shortcut_tests.cpp
    editor/model_asset_drop_presentation_tests.cpp
    engine/feature_registry_tests.cpp
    engine/json_tests.cpp
    engine/model_component_command_tests.cpp
    engine/viewport_service_tests.cpp
    engine/command/camera_command_tests.cpp
    engine/command/composite_command_tests.cpp
    engine/command/dispatcher_tests.cpp
    engine/command/executor_tests.cpp
    engine/command/history_tests.cpp
    engine/command/component_command_binding_tests.cpp
    engine/command/reparent_command_tests.cpp
    engine/command/set_property_command_tests.cpp
    engine/command/set_property_validator_tests.cpp
    engine/command/schema_set_property_command_tests.cpp
    engine/command/text_scene_command_parser_tests.cpp
    engine/frame_timer_tests.cpp
    engine/headless_scene_session_tests.cpp
    engine/render_resource_registry_tests.cpp
    engine/render_server_resource_tests.cpp
    engine/render_submission_builder_tests.cpp
    engine/scene_subsystem_tests.cpp
    engine/static_mesh_shaders_tests.cpp
    engine/view_system_tests.cpp
    input/input_snapshot_tests.cpp
)

target_link_libraries(delta_grfx_engine_tests PRIVATE
    delta_grfx_engine
)

target_compile_definitions(delta_grfx_engine_tests PRIVATE
    DELTA_GRFX_CONTENT_DIR="${PROJECT_SOURCE_DIR}/content"
)

delta_grfx_add_test_suite(delta_grfx_math_tests
    math/axis_tests.cpp
    math/complex_tests.cpp
    math/hard_tests.cpp
    math/householder_tests.cpp
    math/mat_tests.cpp
    math/mat2_tests.cpp
    math/mat3_tests.cpp
    math/mat4_tests.cpp
    math/polar_tests.cpp
    math/quat_tests.cpp
    math/scalar_tests.cpp
    math/se3_tests.cpp
    math/so3_tests.cpp
    math/svd_tests.cpp
    math/transform_tests.cpp
    math/vec_n_tests.cpp
    math/vec_tests.cpp
    math/vec2_tests.cpp
    math/vec3_tests.cpp
    math/vec3_ops_tests.cpp
    math/vec4_tests.cpp
)

add_executable(delta_grfx_math_oracle_dump
    math/oracle_dump.cpp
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
        "${CMAKE_CURRENT_SOURCE_DIR}/math/numpy_oracle_tests.py"
        "$<TARGET_FILE:delta_grfx_math_oracle_dump>"
)

delta_grfx_add_test_suite(delta_grfx_coordinate_tests
    coordinate/coordinate_tests.cpp
)

target_link_libraries(delta_grfx_coordinate_tests PRIVATE
    delta_grfx_coordinate
)

delta_grfx_add_test_suite(delta_grfx_mesh_tests
    mesh/mesh_data_tests.cpp
    mesh/tangent_tests.cpp
)

target_link_libraries(delta_grfx_mesh_tests PRIVATE
    delta_grfx_mesh
)

delta_grfx_add_test_suite(delta_grfx_geometry_tests
    geometry/frustum_tests.cpp
    geometry/plane_tests.cpp
    geometry/point_tests.cpp
    geometry/polygon_tests.cpp
    geometry/segment_tests.cpp
    geometry/triangle_tests.cpp
)

target_link_libraries(delta_grfx_geometry_tests PRIVATE
    delta_grfx_geometry
)

set(DELTA_GRFX_TEST_SCENE_CORE_SOURCES
    "${PROJECT_SOURCE_DIR}/src/camera/projection_edit.cpp"
    "${PROJECT_SOURCE_DIR}/src/command/core/command.cpp"
    "${PROJECT_SOURCE_DIR}/src/command/property/property.cpp"
    "${PROJECT_SOURCE_DIR}/src/command/scene/component_command_binding.cpp"
    ${DELTA_GRFX_FEATURE_SOURCE_FILES}
    "${PROJECT_SOURCE_DIR}/src/io/json.cpp"
    "${PROJECT_SOURCE_DIR}/src/io/json/math_json.cpp"
    "${PROJECT_SOURCE_DIR}/src/render/extract/registry.cpp"
    "${PROJECT_SOURCE_DIR}/src/render/extract/skybox_extraction.cpp"
    "${PROJECT_SOURCE_DIR}/src/schema/runtime/property_access.cpp"
    "${PROJECT_SOURCE_DIR}/src/schema/runtime/registry.cpp"
    "${PROJECT_SOURCE_DIR}/src/scene/component/registry.cpp"
    "${PROJECT_SOURCE_DIR}/src/scene/component/hierarchy/persist.cpp"
    "${PROJECT_SOURCE_DIR}/src/scene/component/hierarchy/schema.cpp"
    "${PROJECT_SOURCE_DIR}/src/scene/component/identity/schema.cpp"
    "${PROJECT_SOURCE_DIR}/src/scene/component/transform/policy.cpp"
    "${PROJECT_SOURCE_DIR}/src/scene/component/transform/persist.cpp"
    "${PROJECT_SOURCE_DIR}/src/scene/component/transform/schema.cpp"
    "${PROJECT_SOURCE_DIR}/src/scene/entity_guid_format.cpp"
    "${PROJECT_SOURCE_DIR}/src/scene/entity_ref.cpp"
    "${PROJECT_SOURCE_DIR}/src/scene/hierarchy.cpp"
    "${PROJECT_SOURCE_DIR}/src/scene/parent_ref.cpp"
    "${PROJECT_SOURCE_DIR}/src/scene/query.cpp"
    "${PROJECT_SOURCE_DIR}/src/scene/schema.cpp"
    "${PROJECT_SOURCE_DIR}/src/scene/tree_format.cpp"
    "${PROJECT_SOURCE_DIR}/src/scene/validation.cpp"
)

set(DELTA_GRFX_TEST_PERSIST_SCENE_SOURCES
    "${PROJECT_SOURCE_DIR}/src/persist/scene/detail/asset_ref_json.cpp"
    "${PROJECT_SOURCE_DIR}/src/persist/scene/detail/entity_guid_json.cpp"
    "${PROJECT_SOURCE_DIR}/src/persist/scene/scene_component_codec.cpp"
    "${PROJECT_SOURCE_DIR}/src/persist/scene/scene_component_codec_registry.cpp"
    "${PROJECT_SOURCE_DIR}/src/persist/scene/scene_codec.cpp"
    "${PROJECT_SOURCE_DIR}/src/persist/scene/scene_file.cpp"
    "${PROJECT_SOURCE_DIR}/src/persist/scene/scene_world_capture.cpp"
    "${PROJECT_SOURCE_DIR}/src/persist/scene/scene_world_loader.cpp"
)

set(DELTA_GRFX_TEST_PERSIST_CAPTURE_SOURCES
    "${PROJECT_SOURCE_DIR}/src/persist/capture/capture_codec.cpp"
    "${PROJECT_SOURCE_DIR}/src/persist/capture/capture_file.cpp"
)

delta_grfx_add_test_suite(delta_grfx_render_tests
    ${DELTA_GRFX_TEST_SCENE_CORE_SOURCES}
    ${DELTA_GRFX_TEST_PERSIST_SCENE_SOURCES}
    "${PROJECT_SOURCE_DIR}/src/render/core/render_frame_data.cpp"
    "${PROJECT_SOURCE_DIR}/src/render/debug/frame_debug_registry.cpp"
    "${PROJECT_SOURCE_DIR}/src/render/debug/gizmo.cpp"
    "${PROJECT_SOURCE_DIR}/src/render/extract/environment_extraction.cpp"
    "${PROJECT_SOURCE_DIR}/src/render/extract/render_extraction.cpp"
    "${PROJECT_SOURCE_DIR}/src/render/ibl/cubemap_pixels.cpp"
    "${PROJECT_SOURCE_DIR}/src/render/ibl/cubemap_math.cpp"
    "${PROJECT_SOURCE_DIR}/src/render/ibl/diffuse_irradiance_bake.cpp"
    "${PROJECT_SOURCE_DIR}/src/render/ibl/skybox_faces.cpp"
    "${PROJECT_SOURCE_DIR}/src/render/ibl/specular_brdf_lut_bake.cpp"
    "${PROJECT_SOURCE_DIR}/src/render/ibl/specular_prefilter_bake.cpp"
    "${PROJECT_SOURCE_DIR}/src/render/server/viewport_debug_resources.cpp"
    "${PROJECT_SOURCE_DIR}/src/render/server/viewport_graph_builder.cpp"
    "${PROJECT_SOURCE_DIR}/src/render/view/debug_view_override.cpp"
    "${PROJECT_SOURCE_DIR}/src/render/view/render_view.cpp"
    "${PROJECT_SOURCE_DIR}/src/render/view/view_builder.cpp"
    render/debug_gizmo_tests.cpp
    render/debug_view_override_tests.cpp
    render/cubemap_pixels_tests.cpp
    render/cubemap_math_tests.cpp
    render/diffuse_irradiance_bake_tests.cpp
    render/extraction_registry_tests.cpp
    render/frame_debug_registry_tests.cpp
    render/frame_prepared_tests.cpp
    render/render_view_tests.cpp
    render/render_frame_data_tests.cpp
    render/render_graph_tests.cpp
    render/render_submission_tests.cpp
    render/light_extraction_tests.cpp
    render/model_extraction_tests.cpp
    render/static_mesh_extraction_tests.cpp
    render/rhi_format_tests.cpp
    render/rhi_state_tests.cpp
    render/rhi_texture_tests.cpp
    render/rhi_texture_transform_tests.cpp
    render/skybox_faces_tests.cpp
    render/specular_brdf_lut_tests.cpp
    render/specular_prefilter_bake_tests.cpp
    render/viewport_debug_resources_tests.cpp
    render/viewport_graph_builder_tests.cpp
    render/view_family_tests.cpp
    render/view_builder_tests.cpp
    render/view_uniform_tests.cpp
)

target_link_libraries(delta_grfx_render_tests PRIVATE
    delta_grfx_color
    delta_grfx_math
    delta_grfx_scene
)

delta_grfx_add_test_suite(delta_grfx_shader_tests
    "${PROJECT_SOURCE_DIR}/src/shader/glsl_compiler.cpp"
    "${PROJECT_SOURCE_DIR}/src/shader/glsl_toolchain.cpp"
    "${PROJECT_SOURCE_DIR}/src/shader/slang_compiler.cpp"
    "${PROJECT_SOURCE_DIR}/src/shader/slang_toolchain.cpp"
    "${PROJECT_SOURCE_DIR}/src/shader/subprocess_compiler.cpp"
    shader/glsl_compiler_tests.cpp
    shader/glsl_toolchain_tests.cpp
    shader/slang_compiler_tests.cpp
    shader/slang_toolchain_tests.cpp
    shader/source_tests.cpp
)

target_link_libraries(delta_grfx_shader_tests PRIVATE
    delta_grfx_shader
)

target_compile_definitions(delta_grfx_shader_tests PRIVATE
    DELTA_GRFX_CONTENT_DIR="${PROJECT_SOURCE_DIR}/content"
)

delta_grfx_add_test_suite(delta_grfx_scene_tests
    ${DELTA_GRFX_TEST_SCENE_CORE_SOURCES}
    ${DELTA_GRFX_TEST_PERSIST_SCENE_SOURCES}
    ${DELTA_GRFX_TEST_PERSIST_CAPTURE_SOURCES}
    scene/entity_preset_tests.cpp
    scene/camera_component_tests.cpp
    scene/entity_tests.cpp
    scene/hierarchy_tests.cpp
    scene/model_component_tests.cpp
    scene/model_schema_tests.cpp
    persist/capture_file_tests.cpp
    persist/scene_component_codec_registry_tests.cpp
    persist/scene_file_tests.cpp
    scene/query_tests.cpp
    scene/schema_tests.cpp
    scene/transform_policy_tests.cpp
    scene/schema_property_value_tests.cpp
    scene/schema_property_binding_tests.cpp
    scene/schema_property_builder_tests.cpp
    scene/validation_tests.cpp
    scene/world_tests.cpp
    scene/world_spawn_tests.cpp
    scene/world_camera_tests.cpp
    scene/world_identity_tests.cpp
)

target_link_libraries(delta_grfx_scene_tests PRIVATE
    delta_grfx_scene
)
