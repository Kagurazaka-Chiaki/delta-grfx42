#version 450 core

layout(location = 0) out vec2 ndc_position;

void main() {
    vec2 positions[3] = vec2[](
        vec2(-1.0, -1.0),
        vec2( 3.0, -1.0),
        vec2(-1.0,  3.0)
    );

    ndc_position = positions[gl_VertexID];
    gl_Position = vec4(ndc_position, 0.0, 1.0);
}
