#version 450 core

layout(location = 0) out vec2 tex_coord;

layout(location = 1) uniform vec4 u_rect_ndc;

void main() {
    vec2 positions[6] = vec2[](
        vec2(0.0, 0.0),
        vec2(1.0, 0.0),
        vec2(1.0, 1.0),
        vec2(0.0, 0.0),
        vec2(1.0, 1.0),
        vec2(0.0, 1.0)
    );

    vec2 uv = positions[gl_VertexID];
    tex_coord = vec2(uv.x, uv.y);
    vec2 ndc = mix(u_rect_ndc.xy, u_rect_ndc.zw, uv);
    gl_Position = vec4(ndc, 0.0, 1.0);
}
