#version 450 core

layout(location = 0) in vec3 in_position;
layout(location = 1) in vec3 in_normal;
layout(location = 2) in vec2 in_tex_coord;
layout(location = 3) in vec4 in_tangent;

layout(location = 0) out vec3 world_position;
layout(location = 1) out vec3 world_normal;
layout(location = 2) out vec2 tex_coord;
layout(location = 3) out vec4 world_tangent;

// View block 和 C++ 侧 uniform layout 保持一致；fragment 阶段会读取 camera_position。
layout(row_major, std140, binding = 0) uniform ViewUniformBlock {
    mat4 view;
    mat4 projection;
    mat4 view_projection;
    vec4 camera_position;
};

// Primitive block 复用静态网格材质通路，fragment 阶段会读取材质和光照字段。
layout(row_major, std140, binding = 1) uniform PrimitiveUniformBlock {
    mat4 local_to_world;
    vec4 material_base_color;
    int material_has_base_color_texture;
    float material_metallic_factor;
    float material_roughness_factor;
    int material_has_metallic_roughness_texture;
    int material_has_emissive_texture;
    int material_has_occlusion_texture;
    int material_has_normal_texture;
    float material_occlusion_strength;
    float material_normal_scale;
    float material_padding0;
    float material_padding1;
    float material_padding2;
    vec4 material_emissive_factor;
    vec4 light_direction;
    vec4 light_color_intensity;
    vec4 ambient_color_intensity;
};

void main() {
    vec4 world = local_to_world * vec4(in_position, 1.0);

    world_position = world.xyz;
    world_normal = normalize(mat3(local_to_world) * normalize(in_normal));
    vec3 tangent = normalize(mat3(local_to_world) * normalize(in_tangent.xyz));
    tangent = normalize(tangent - world_normal * dot(world_normal, tangent));
    world_tangent = vec4(tangent, in_tangent.w);
    tex_coord = in_tex_coord;

    // ASCII: clip = VP * M * local_position。
    gl_Position = view_projection * world;
}
