#version 450 core

in vec3 skybox_direction;

layout(binding = 0) uniform samplerCube skybox_texture;

out vec4 out_color;

void main() {
    out_color = texture(skybox_texture, normalize(skybox_direction));
}
