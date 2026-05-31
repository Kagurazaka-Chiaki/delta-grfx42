#version 450 core

layout(location = 0) in vec3 in_position;

uniform mat4 u_view_projection_without_translation;

out vec3 skybox_direction;

void main() {
    skybox_direction = vec3(in_position.x, in_position.z, -in_position.y);
    vec4 clip_position = u_view_projection_without_translation * vec4(in_position, 1.0);
    gl_Position = clip_position.xyww;
}
