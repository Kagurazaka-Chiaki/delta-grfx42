#version 450 core

layout(location = 0) in vec3 world_normal;
layout(location = 1) in vec2 tex_coord;

layout(location = 0) out vec4 out_color;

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

layout(binding = 0) uniform sampler2D base_color_texture;

void main() {
    vec4 texture_color = material_has_base_color_texture != 0
        ? texture(base_color_texture, tex_coord)
        : vec4(1.0, 1.0, 1.0, 1.0);
    vec4 base_color = material_base_color * texture_color;

    vec3 normal = normalize(world_normal);
    vec3 to_light = normalize(-light_direction.xyz);
    float lambert = max(dot(normal, to_light), 0.0);
    vec3 ambient = ambient_color_intensity.rgb * ambient_color_intensity.a;
    vec3 diffuse = light_color_intensity.rgb * light_color_intensity.a * lambert;

    out_color = vec4(base_color.rgb * (ambient + diffuse), base_color.a);
}
