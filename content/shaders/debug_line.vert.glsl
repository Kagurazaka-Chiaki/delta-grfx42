#version 450 core

layout(location = 0) in vec3 in_position;
layout(location = 1) in vec4 in_color;

layout(location = 0) out vec4 line_color;

layout(location = 0) uniform mat4 u_view_projection;

void main() {
    line_color = in_color;
    gl_Position = u_view_projection * vec4(in_position, 1.0);
}
