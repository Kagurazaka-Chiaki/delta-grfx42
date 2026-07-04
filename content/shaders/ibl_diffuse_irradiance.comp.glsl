#version 430 core

layout(local_size_x = 8, local_size_y = 8, local_size_z = 1) in;

layout(binding = 0) uniform samplerCube u_source_cubemap;
layout(rgba16f, binding = 0) writeonly uniform imageCube u_diffuse_irradiance_cubemap;

layout(location = 0) uniform int u_sample_size;
layout(location = 1) uniform int u_output_size;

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

float areaElement(float x, float y) {
    return atan(x * y, sqrt(x * x + y * y + 1.0));
}

float cubemapTexelSolidAngle(int x, int y, int size) {
    float inv_size = 1.0 / float(size);
    float u0 = 2.0 * float(x) * inv_size - 1.0;
    float v0 = 2.0 * float(y) * inv_size - 1.0;
    float u1 = 2.0 * float(x + 1) * inv_size - 1.0;
    float v1 = 2.0 * float(y + 1) * inv_size - 1.0;
    return areaElement(u1, v1) - areaElement(u0, v1) - areaElement(u1, v0) + areaElement(u0, v0);
}

void main() {
    ivec3 pixel = ivec3(gl_GlobalInvocationID);
    if (pixel.x >= u_output_size || pixel.y >= u_output_size || pixel.z >= 6) {
        return;
    }

    vec3 normal = cubemapTexelDirection(pixel.z, pixel.x, pixel.y, u_output_size);
    vec3 sum = vec3(0.0);

    for (int face = 0; face < 6; ++face) {
        for (int y = 0; y < u_sample_size; ++y) {
            for (int x = 0; x < u_sample_size; ++x) {
                vec3 light_dir = cubemapTexelDirection(face, x, y, u_sample_size);
                float ndotl = max(dot(normal, light_dir), 0.0);
                if (ndotl <= 0.0) {
                    continue;
                }

                float solid_angle = cubemapTexelSolidAngle(x, y, u_sample_size);
                sum += texture(u_source_cubemap, light_dir).rgb * ndotl * solid_angle;
            }
        }
    }

    imageStore(u_diffuse_irradiance_cubemap, pixel, vec4(sum / PI, 1.0));
}
