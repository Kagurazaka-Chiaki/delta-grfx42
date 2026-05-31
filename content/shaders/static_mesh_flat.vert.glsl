#version 450 core

layout(location = 0) in vec3 in_position;
layout(location = 1) in vec3 in_normal;
layout(location = 2) in vec2 in_tex_coord;

layout(location = 0) out vec3 world_normal;
layout(location = 1) out vec2 tex_coord;

layout(row_major, std140, binding = 0) uniform ViewUniformBlock {
    mat4 view;
    mat4 projection;
    mat4 view_projection;
};

layout(row_major, std140, binding = 1) uniform PrimitiveUniformBlock {
    mat4 local_to_world;
    vec4 material_base_color;
    int material_has_base_color_texture;
    float material_metallic_factor;
    float material_roughness_factor;
    vec4 light_direction;
    vec4 light_color_intensity;
    vec4 ambient_color_intensity;
};

void main() {
    world_normal = normalize(mat3(local_to_world) * normalize(in_normal));
    tex_coord = in_tex_coord;
    gl_Position = view_projection * local_to_world * vec4(in_position, 1.0);
}
