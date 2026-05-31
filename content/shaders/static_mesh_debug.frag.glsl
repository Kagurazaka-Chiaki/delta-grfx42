#version 450 core

layout(location = 0) in vec3 vertex_color;
layout(location = 1) in vec2 tex_coord;

layout(location = 0) out vec4 out_color;

layout(row_major, std140, binding = 1) uniform PrimitiveUniformBlock {
    mat4 local_to_world;
    vec4 material_base_color;
    int material_has_base_color_texture;
    float material_metallic_factor;
    float material_roughness_factor;
};

void main() {
    out_color = vec4(vertex_color, 1.0);
}
