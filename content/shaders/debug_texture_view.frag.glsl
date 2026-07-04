#version 450 core

layout(location = 0) in vec2 tex_coord;

layout(location = 0) out vec4 out_color;

layout(location = 0) uniform sampler2D u_texture_2d;
layout(location = 2) uniform int u_mode;
layout(location = 3) uniform samplerCube u_texture_cube;
layout(location = 4) uniform int u_source_kind;
layout(location = 5) uniform int u_cube_face;
layout(location = 6) uniform int u_mip;

vec3 cubeFaceDirection(int face, vec2 uv) {
    float s = uv.x * 2.0 - 1.0;
    float t = uv.y * 2.0 - 1.0;

    if (face == 0) {
        return normalize(vec3(1.0, -t, -s));
    }
    if (face == 1) {
        return normalize(vec3(-1.0, -t, s));
    }
    if (face == 2) {
        return normalize(vec3(s, 1.0, t));
    }
    if (face == 3) {
        return normalize(vec3(s, -1.0, -t));
    }
    if (face == 4) {
        return normalize(vec3(s, -t, 1.0));
    }
    return normalize(vec3(-s, -t, -1.0));
}

void main() {
    vec4 sample_color = u_source_kind == 1
        ? textureLod(u_texture_cube, cubeFaceDirection(u_cube_face, tex_coord), float(u_mip))
        : textureLod(u_texture_2d, tex_coord, float(u_mip));
    if (u_mode == 2) {
        out_color = vec4(vec3(sample_color.r), 1.0);
        return;
    }

    vec3 rgb = sample_color.rgb;
    if (u_mode == 1) {
        rgb = pow(max(rgb, vec3(0.0)), vec3(1.0 / 2.2));
    }
    out_color = vec4(rgb, 1.0);
}
