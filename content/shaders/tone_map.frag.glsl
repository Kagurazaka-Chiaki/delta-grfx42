#version 450 core

layout(location = 0) in vec2 tex_coord;

layout(location = 0) out vec4 out_color;

layout(location = 0) uniform sampler2D u_scene_color;
layout(location = 1) uniform vec4 u_tone_map_params;

vec3 acesFitted(vec3 color) {
    const mat3 input_matrix = mat3(
        vec3(0.59719, 0.35458, 0.04823),
        vec3(0.07600, 0.90834, 0.01566),
        vec3(0.02840, 0.13383, 0.83777)
    );
    const mat3 output_matrix = mat3(
        vec3(1.60475, -0.53108, -0.07367),
        vec3(-0.10208, 1.10813, -0.00605),
        vec3(-0.00327, -0.07276, 1.07602)
    );

    color = input_matrix * color;
    vec3 a = color * (color + 0.0245786) - 0.000090537;
    vec3 b = color * (0.983729 * color + 0.4329510) + 0.238081;
    color = a / b;
    return clamp(output_matrix * color, 0.0, 1.0);
}

void main() {
    float exposure_stops = u_tone_map_params.x;
    vec3 color = max(texture(u_scene_color, tex_coord).rgb, vec3(0.0));
    color *= pow(2.0, exposure_stops);
    out_color = vec4(acesFitted(color), 1.0);
}
