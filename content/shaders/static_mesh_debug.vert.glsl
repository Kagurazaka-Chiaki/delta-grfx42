#version 450 core

layout(location = 0) in vec3 in_position;
layout(location = 1) in vec3 in_normal;
layout(location = 2) in vec2 in_tex_coord;

layout(location = 0) out vec3 vertex_color;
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
};

void main() {
    vertex_color = normalize(in_normal) * 0.5 + 0.5;
    tex_coord = in_tex_coord;
    gl_Position = view_projection * local_to_world * vec4(in_position, 1.0);
}
