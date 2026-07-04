#version 430 core

layout(local_size_x = 8, local_size_y = 8, local_size_z = 1) in;

layout(binding = 0) uniform samplerCube u_source_cubemap;
layout(rgba16f, binding = 0) writeonly uniform imageCube u_specular_prefiltered_cubemap;

layout(location = 0) uniform int u_mip_size;
layout(location = 1) uniform int u_mip_index;
layout(location = 2) uniform int u_mip_count;
layout(location = 3) uniform int u_sample_count;

const float PI = 3.14159265358979323846;

vec3 cubemapTexelDirection(int face, int x, int y, int size) {
    float u = 2.0 * (float(x) + 0.5) / float(size) - 1.0;
    float v = 2.0 * (float(y) + 0.5) / float(size) - 1.0;

    if (face == 0) {
        return normalize(vec3(1.0, -v, -u));
    }
    if (face == 1) {
        return normalize(vec3(-1.0, -v, u));
    }
    if (face == 2) {
        return normalize(vec3(u, 1.0, v));
    }
    if (face == 3) {
        return normalize(vec3(u, -1.0, -v));
    }
    if (face == 4) {
        return normalize(vec3(u, -v, -1.0));
    }
    return normalize(vec3(-u, -v, 1.0));
}

float radicalInverseVdc(uint bits) {
    bits = (bits << 16U) | (bits >> 16U);
    bits = ((bits & 0x55555555U) << 1U) | ((bits & 0xAAAAAAAAU) >> 1U);
    bits = ((bits & 0x33333333U) << 2U) | ((bits & 0xCCCCCCCCU) >> 2U);
    bits = ((bits & 0x0F0F0F0FU) << 4U) | ((bits & 0xF0F0F0F0U) >> 4U);
    bits = ((bits & 0x00FF00FFU) << 8U) | ((bits & 0xFF00FF00U) >> 8U);
    return float(bits) * 2.3283064365386963e-10;
}

vec2 hammersley(uint index, uint sample_count) {
    return vec2(float(index) / float(sample_count), radicalInverseVdc(index));
}

vec3 importanceSampleGgx(vec2 xi, float roughness) {
    float alpha = roughness * roughness;
    float alpha2 = alpha * alpha;
    float phi = 2.0 * PI * xi.x;
    float cos_theta = sqrt((1.0 - xi.y) / (1.0 + (alpha2 - 1.0) * xi.y));
    float sin_theta = sqrt(max(1.0 - cos_theta * cos_theta, 0.0));
    return vec3(cos(phi) * sin_theta, sin(phi) * sin_theta, cos_theta);
}

vec3 tangentToWorld(vec3 tangent_space, vec3 normal) {
    vec3 up = abs(normal.z) < 0.999 ? vec3(0.0, 0.0, 1.0) : vec3(1.0, 0.0, 0.0);
    vec3 tangent = normalize(cross(up, normal));
    vec3 bitangent = cross(normal, tangent);
    return normalize(tangent * tangent_space.x + bitangent * tangent_space.y + normal * tangent_space.z);
}

vec3 prefilterDirection(vec3 reflection_direction, float roughness, uint sample_count) {
    reflection_direction = normalize(reflection_direction);
    if (roughness <= 0.0001) {
        return texture(u_source_cubemap, reflection_direction).rgb;
    }

    vec3 prefiltered_color = vec3(0.0);
    float total_weight = 0.0;
    for (uint sample_index = 0U; sample_index < sample_count; ++sample_index) {
        vec2 xi = hammersley(sample_index, sample_count);
        vec3 half_vector = tangentToWorld(importanceSampleGgx(xi, roughness), reflection_direction);
        vec3 light_dir = normalize(2.0 * dot(reflection_direction, half_vector) * half_vector - reflection_direction);
        float n_dot_l = max(dot(reflection_direction, light_dir), 0.0);
        if (n_dot_l <= 0.0) {
            continue;
        }

        prefiltered_color += texture(u_source_cubemap, light_dir).rgb * n_dot_l;
        total_weight += n_dot_l;
    }

    return total_weight > 0.0 ? prefiltered_color / total_weight : texture(u_source_cubemap, reflection_direction).rgb;
}

void main() {
    ivec3 pixel = ivec3(gl_GlobalInvocationID);
    if (pixel.x >= u_mip_size || pixel.y >= u_mip_size || pixel.z >= 6) {
        return;
    }

    float roughness = u_mip_count > 1 ? float(u_mip_index) / float(u_mip_count - 1) : 0.0;
    vec3 reflection_direction = cubemapTexelDirection(pixel.z, pixel.x, pixel.y, u_mip_size);
    vec3 color = prefilterDirection(reflection_direction, roughness, uint(u_sample_count));
    imageStore(u_specular_prefiltered_cubemap, pixel, vec4(max(color, vec3(0.0)), 1.0));
}
