#version 450 core

layout(location = 0) in vec3 world_position;
layout(location = 1) in vec3 world_normal;
layout(location = 2) in vec2 tex_coord;

layout(location = 0) out vec4 out_color;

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

layout(row_major, std140, binding = 0) uniform ViewUniformBlock {
    mat4 view;
    mat4 projection;
    mat4 view_projection;
    vec4 camera_position;
};

layout(binding = 0) uniform sampler2D base_color_texture;

void main() {
    vec4 texture_color = material_has_base_color_texture != 0
        ? texture(base_color_texture, tex_coord)
        : vec4(1.0, 1.0, 1.0, 1.0);
    vec4 base_color = material_base_color * texture_color;

    vec3 normal = normalize(world_normal);
    vec3 to_light = normalize(-light_direction.xyz);
    vec3 to_view = normalize(camera_position.xyz - world_position);
    vec3 half_vector = normalize(to_light + to_view);
    float lambert = max(dot(normal, to_light), 0.0);
    float specular_power = mix(8.0, 96.0, clamp(1.0 - material_roughness_factor, 0.0, 1.0));
    float specular = pow(max(dot(normal, half_vector), 0.0), specular_power) * lambert;
    vec3 ambient = ambient_color_intensity.rgb * ambient_color_intensity.a;
    vec3 diffuse = light_color_intensity.rgb * light_color_intensity.a * lambert;
    vec3 specular_color = light_color_intensity.rgb * light_color_intensity.a * specular * 0.25;

    out_color = vec4(base_color.rgb * (ambient + diffuse) + specular_color, base_color.a);
}
