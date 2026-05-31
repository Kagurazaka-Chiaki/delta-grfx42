#version 450 core

layout(location = 0) in vec2 tex_coord;

layout(location = 0) out vec4 out_color;

layout(row_major, std140, binding = 1) uniform PrimitiveUniformBlock {
    mat4 local_to_world;
    vec4 material_base_color;
    int material_has_base_color_texture;
    float material_metallic_factor;
    float material_roughness_factor;
};

layout(binding = 0) uniform sampler2D base_color_texture;

void main() {
    vec4 texture_color = material_has_base_color_texture != 0
        ? texture(base_color_texture, tex_coord)
        : vec4(1.0, 1.0, 1.0, 1.0);
    out_color = material_base_color * texture_color;
}
