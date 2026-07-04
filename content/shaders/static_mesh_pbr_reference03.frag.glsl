#version 450 core

layout(location = 0) in vec3 world_position;
layout(location = 1) in vec3 world_normal;
layout(location = 2) in vec2 tex_coord;
layout(location = 3) in vec4 world_tangent;

layout(location = 0) out vec4 out_color;

layout(row_major, std140, binding = 0) uniform ViewUniformBlock {
    mat4 view;
    mat4 projection;
    mat4 view_projection;
    vec4 camera_position;
};

layout(row_major, std140, binding = 2) uniform EnvironmentUniformBlock {
    vec4 sky_color_diffuse_intensity;
    vec4 ground_color_specular_intensity;
    vec4 ibl_specular_lod;
    vec4 pbr_debug;
    vec4 point_light_positions[4];
    vec4 point_light_colors_intensities[4];
    vec4 point_light_count;
};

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

layout(binding = 0) uniform sampler2D base_color_texture;
layout(binding = 1) uniform samplerCube diffuse_irradiance_cubemap;
layout(binding = 2) uniform sampler2D metallic_roughness_texture;
layout(binding = 3) uniform sampler2D emissive_texture;
layout(binding = 4) uniform sampler2D occlusion_texture;
layout(binding = 5) uniform sampler2D normal_texture;
layout(binding = 6) uniform samplerCube specular_prefiltered_cubemap;
layout(binding = 7) uniform sampler2D specular_brdf_lut;

const float PI = 3.14159265359;
const int PBR_DEBUG_FINAL = 0;
const int PBR_DEBUG_DIRECT_SPECULAR = 1;
const int PBR_DEBUG_DIFFUSE_IBL = 2;
const int PBR_DEBUG_PREFILTERED_SPECULAR = 3;
const int PBR_DEBUG_SPECULAR_BRDF = 4;
const int PBR_DEBUG_SPECULAR_IBL = 5;
const int PBR_DEBUG_PREFILTERED_SPECULAR_F0 = 6;
const int PBR_DEBUG_SPECULAR_WEIGHT = 7;
const int PBR_DEBUG_F0 = 8;
const int PBR_DEBUG_METALLIC_ROUGHNESS = 9;
const int MAX_PBR_POINT_LIGHTS = 4;

vec3 safeNormalize(vec3 v, vec3 fallback) {
    float len2 = dot(v, v);
    return len2 > 1e-8 ? v * inversesqrt(len2) : fallback;
}

vec3 worldToIblDirection(vec3 direction) {
    return safeNormalize(direction, vec3(0.0, 1.0, 0.0));
}

vec3 fresnelSchlick(float cos_theta, vec3 f0) {
    return f0 + (1.0 - f0) * pow(clamp(1.0 - cos_theta, 0.0, 1.0), 5.0);
}

vec3 fresnelSchlickRoughness(float cos_theta, vec3 f0, float roughness) {
    return f0 + (max(vec3(1.0 - roughness), f0) - f0) * pow(clamp(1.0 - cos_theta, 0.0, 1.0), 5.0);
}

float distributionGGX(vec3 normal, vec3 half_vector, float roughness) {
    float alpha = roughness * roughness;
    float alpha2 = alpha * alpha;
    float n_dot_h = max(dot(normal, half_vector), 0.0);
    float n_dot_h2 = n_dot_h * n_dot_h;
    float denom = n_dot_h2 * (alpha2 - 1.0) + 1.0;

    return alpha2 / max(PI * denom * denom, 0.0001);
}

float geometrySchlickGGX(float n_dot_x, float roughness) {
    float r = roughness + 1.0;
    float k = (r * r) / 8.0;

    return n_dot_x / max(n_dot_x * (1.0 - k) + k, 0.0001);
}

float geometrySmith(vec3 normal, vec3 view_dir, vec3 light_dir, float roughness) {
    float n_dot_v = max(dot(normal, view_dir), 0.0);
    float n_dot_l = max(dot(normal, light_dir), 0.0);

    return geometrySchlickGGX(n_dot_v, roughness) * geometrySchlickGGX(n_dot_l, roughness);
}

vec3 derivativeSurfaceNormal() {
    vec3 normal = safeNormalize(world_normal, vec3(0.0, 0.0, 1.0));
    if (material_has_normal_texture == 0) {
        return normal;
    }

    vec3 position_dx = dFdx(world_position);
    vec3 position_dy = dFdy(world_position);
    vec2 uv_dx = dFdx(tex_coord);
    vec2 uv_dy = dFdy(tex_coord);
    vec3 tangent = safeNormalize(position_dx * uv_dy.t - position_dy * uv_dx.t, vec3(1.0, 0.0, 0.0));
    tangent = safeNormalize(tangent - normal * dot(normal, tangent), vec3(1.0, 0.0, 0.0));
    vec3 bitangent = safeNormalize(-cross(normal, tangent), vec3(0.0, 1.0, 0.0));

    vec3 tangent_normal = texture(normal_texture, tex_coord).xyz * 2.0 - 1.0;
    tangent_normal.xy *= material_normal_scale;
    tangent_normal = safeNormalize(tangent_normal, vec3(0.0, 0.0, 1.0));

    return safeNormalize(mat3(tangent, bitangent, normal) * tangent_normal, normal);
}

vec3 directPbrLighting(
    vec3 normal,
    vec3 view_dir,
    vec3 light_dir,
    vec3 radiance,
    vec3 albedo,
    float metallic,
    float roughness,
    vec3 f0,
    out vec3 direct_specular
) {
    vec3 half_vector = safeNormalize(view_dir + light_dir, normal);
    vec3 fresnel = fresnelSchlick(max(dot(half_vector, view_dir), 0.0), f0);
    float normal_distribution = distributionGGX(normal, half_vector, roughness);
    float geometry = geometrySmith(normal, view_dir, light_dir, roughness);

    float n_dot_l = max(dot(normal, light_dir), 0.0);
    float n_dot_v = max(dot(normal, view_dir), 0.0);
    vec3 specular = (normal_distribution * geometry * fresnel) / max(4.0 * n_dot_v * n_dot_l, 0.0001);
    vec3 kS = fresnel;
    vec3 kD = (vec3(1.0) - kS) * (1.0 - metallic);
    vec3 diffuse = kD * albedo / PI;

    direct_specular = specular * radiance * n_dot_l;
    return (diffuse + specular) * radiance * n_dot_l;
}

bool writePbrDebugColor(
    int mode,
    vec3 direct_specular,
    vec3 diffuse_ibl,
    vec3 prefiltered_specular,
    vec2 specular_brdf,
    vec3 specular_ibl,
    vec3 prefiltered_specular_f0,
    vec3 specular_weight,
    vec3 f0,
    float metallic,
    float roughness,
    float alpha
) {
    if (mode == PBR_DEBUG_FINAL) {
        return false;
    }

    vec3 debug_color = vec3(0.0);
    if (mode == PBR_DEBUG_DIRECT_SPECULAR) {
        debug_color = direct_specular;
    } else if (mode == PBR_DEBUG_DIFFUSE_IBL) {
        debug_color = diffuse_ibl;
    } else if (mode == PBR_DEBUG_PREFILTERED_SPECULAR) {
        debug_color = prefiltered_specular;
    } else if (mode == PBR_DEBUG_SPECULAR_BRDF) {
        debug_color = vec3(specular_brdf, 0.0);
    } else if (mode == PBR_DEBUG_SPECULAR_IBL) {
        debug_color = specular_ibl;
    } else if (mode == PBR_DEBUG_PREFILTERED_SPECULAR_F0) {
        debug_color = prefiltered_specular_f0;
    } else if (mode == PBR_DEBUG_SPECULAR_WEIGHT) {
        debug_color = specular_weight;
    } else if (mode == PBR_DEBUG_F0) {
        debug_color = f0;
    } else if (mode == PBR_DEBUG_METALLIC_ROUGHNESS) {
        debug_color = vec3(metallic, roughness, 0.0);
    }

    out_color = vec4(debug_color, alpha);
    return true;
}

void main() {
    vec4 texture_color = material_has_base_color_texture != 0
        ? texture(base_color_texture, tex_coord)
        : vec4(1.0, 1.0, 1.0, 1.0);

    vec4 base_color = material_base_color * texture_color;
    vec3 albedo = max(base_color.rgb, vec3(0.0));
    float metallic = material_metallic_factor;
    float roughness = material_roughness_factor;
    if (material_has_metallic_roughness_texture != 0) {
        vec4 metallic_roughness = texture(metallic_roughness_texture, tex_coord);
        roughness *= metallic_roughness.g;
        metallic *= metallic_roughness.b;
    }
    metallic = clamp(metallic, 0.0, 1.0);
    roughness = clamp(roughness, 0.04, 1.0);

    vec3 normal = derivativeSurfaceNormal();
    vec3 view_dir = normalize(camera_position.xyz - world_position);
    vec3 light_dir = normalize(-light_direction.xyz);
    vec3 f0 = mix(vec3(0.04), albedo, metallic);
    float n_dot_v = max(dot(normal, view_dir), 0.0);

    vec3 radiance = light_color_intensity.rgb * light_color_intensity.a;
    vec3 directional_direct_specular = vec3(0.0);
    vec3 directional_direct = directPbrLighting(
        normal,
        view_dir,
        light_dir,
        radiance,
        albedo,
        metallic,
        roughness,
        f0,
        directional_direct_specular
    );

    vec3 point_direct = vec3(0.0);
    vec3 point_direct_specular = vec3(0.0);
    int point_count = min(int(point_light_count.x + 0.5), MAX_PBR_POINT_LIGHTS);
    for (int light_index = 0; light_index < point_count; ++light_index) {
        vec3 to_light = point_light_positions[light_index].xyz - world_position;
        float distance2 = max(dot(to_light, to_light), 0.0001);
        vec3 point_light_dir = to_light * inversesqrt(distance2);
        vec3 point_radiance =
            point_light_colors_intensities[light_index].rgb *
            point_light_colors_intensities[light_index].a /
            distance2;
        vec3 point_specular = vec3(0.0);
        point_direct += directPbrLighting(
            normal,
            view_dir,
            point_light_dir,
            point_radiance,
            albedo,
            metallic,
            roughness,
            f0,
            point_specular
        );
        point_direct_specular += point_specular;
    }

    vec3 fresnel_ambient = fresnelSchlickRoughness(n_dot_v, f0, roughness);
    vec3 kS = fresnel_ambient;
    vec3 kD = (vec3(1.0) - kS) * (1.0 - metallic);

    vec3 irradiance = texture(diffuse_irradiance_cubemap, worldToIblDirection(normal)).rgb;
    vec3 diffuse_ambient = irradiance * albedo;
    vec3 reflection_dir = reflect(-view_dir, normal);
    vec3 ibl_reflection_dir = worldToIblDirection(reflection_dir);
    float specular_lod = clamp(roughness, 0.0, 1.0) * ibl_specular_lod.x;
    vec3 prefiltered_specular = textureLod(specular_prefiltered_cubemap, ibl_reflection_dir, specular_lod).rgb;
    vec2 specular_brdf = texture(specular_brdf_lut, vec2(n_dot_v, roughness)).rg;
    vec3 specular_weight = fresnel_ambient * specular_brdf.x + specular_brdf.y;
    vec3 prefiltered_specular_f0 = prefiltered_specular * f0;
    vec3 specular_ambient = prefiltered_specular * specular_weight * ground_color_specular_intensity.a;
    float occlusion = 1.0;
    if (material_has_occlusion_texture != 0) {
        float ambient_occlusion = texture(occlusion_texture, tex_coord).r;
        occlusion = mix(1.0, ambient_occlusion, material_occlusion_strength);
    }
    vec3 ambient = (kD * diffuse_ambient * sky_color_diffuse_intensity.a + specular_ambient) * occlusion;

    vec3 emissive = material_emissive_factor.rgb;
    if (material_has_emissive_texture != 0) {
        emissive *= texture(emissive_texture, tex_coord).rgb;
    }

    vec3 direct_specular = directional_direct_specular + point_direct_specular;
    int pbr_debug_mode = int(pbr_debug.x + 0.5);
    if (writePbrDebugColor(
            pbr_debug_mode,
            direct_specular,
            kD * diffuse_ambient * sky_color_diffuse_intensity.a,
            prefiltered_specular,
            specular_brdf,
            specular_ambient,
            prefiltered_specular_f0,
            specular_weight,
            f0,
            metallic,
            roughness,
            base_color.a
        )) {
        return;
    }

    vec3 color = ambient + directional_direct + point_direct + emissive;
    out_color = vec4(color, base_color.a);
}
