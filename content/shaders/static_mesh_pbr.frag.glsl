#version 450 core

layout(location = 0) in vec3 world_position;
layout(location = 1) in vec3 world_normal;
layout(location = 2) in vec2 tex_coord;
layout(location = 3) in vec4 world_tangent;

layout(location = 0) out vec4 out_color;

// camera_position 是世界空间相机位置，用于从 fragment 世界坐标计算视线方向 V。
layout(row_major, std140, binding = 0) uniform ViewUniformBlock {
    mat4 view;
    mat4 projection;
    mat4 view_projection;
    vec4 camera_position;
};

// EnvironmentUniformBlock 是 PBR v1 的程序化环境光输入：rgb 是颜色，a 是强度。
layout(row_major, std140, binding = 2) uniform EnvironmentUniformBlock {
    vec4 sky_color_diffuse_intensity;
    vec4 ground_color_specular_intensity;
    vec4 ibl_specular_lod;
    vec4 pbr_debug;
    vec4 point_light_positions[4];
    vec4 point_light_colors_intensities[4];
    vec4 point_light_count;
};

// 必须和 C++ 侧 PrimitiveUniformBlock 的 std140 布局保持同步。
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

// 这是第一版静态网格 PBR shader：消费 glTF 的 baseColor / metallic / roughness，
// 使用 camera_position 和程序化环境光，但暂时不做 IBL、shadow 或 normal map。
//
// GGX 是 Trowbridge-Reitz 微表面法线分布模型。直观理解：它描述材质表面
// 很多微小镜面法线有多少比例正好朝向 half vector H，从而决定高光形状。
//
// Cook-Torrance specular:
//   specular = D * G * F / (4 * (N.V) * (N.L))
//
// 本文件里的变量代入：
//   N = normal
//   V = view_dir
//   L = light_dir
//   H = half_vector = normalize(V + L)
//   D = normal_distribution = distributionGGX(N, H, roughness)
//   G = geometry = geometrySmith(N, V, L, roughness)
//   F = fresnel = fresnelSchlick(H.V, F0)
//
// 所以代码里的镜面 BRDF 等价于：
//   specular =
//       distributionGGX(N, H, roughness)
//     * geometrySmith(N, V, L, roughness)
//     * fresnelSchlick(H.V, F0)
//     / (4 * (N.V) * (N.L))
//
// GGX normal distribution:
//   D_GGX = a^2 / (pi * ((N.H)^2 * (a^2 - 1) + 1)^2)
//   a = roughness^2
vec3 fresnelSchlick(float cos_theta, vec3 f0) {
    // Schlick Fresnel 近似：F = F0 + (1 - F0) * (1 - cosTheta)^5。
    return f0 + (1.0 - f0) * pow(clamp(1.0 - cos_theta, 0.0, 1.0), 5.0);
}

// distributionGGX 是 Cook-Torrance BRDF 的 D 项，也叫 normal distribution function。
// 它回答的问题是：表面上有多少微小镜面法线刚好朝向 half vector H。
//
// roughness 小时，微表面方向更集中，只有 H 接近 N 时 D 才会很大，高光窄而亮；
// roughness 大时，微表面方向更分散，D 分布更宽，高光也更宽、更柔。
//
// 这里先把 glTF 的 perceptual roughness 转成 alpha：
//   alpha = roughness^2
// 再代入 GGX：
//   D = alpha^2 / (pi * ((N.H)^2 * (alpha^2 - 1) + 1)^2)
float distributionGGX(vec3 normal, vec3 half_vector, float roughness) {
    float alpha = roughness * roughness;
    float alpha2 = alpha * alpha;
    float n_dot_h = max(dot(normal, half_vector), 0.0);
    float n_dot_h2 = n_dot_h * n_dot_h;
    float denom = (n_dot_h2 * (alpha2 - 1.0) + 1.0);

    return alpha2 / max(PI * denom * denom, 0.0001);
}

// Schlick-GGX 是 Smith geometry term 的快速近似。
// 它估计单侧方向 X 上的微表面可见比例，X 可以是视线 V，也可以是光线 L：
//   G1(N.X) = N.X / (N.X * (1 - k) + k)
//
// roughness 越大，微表面越杂乱，自遮挡越强，G1 会更小；N.X 越接近 0，
// 方向越贴近表面，也更容易被别的微表面挡住。
float geometrySchlickGGX(float n_dot_x, float roughness) {
    // Direct lighting 常用 remap：k = (roughness + 1)^2 / 8。
    float r = roughness + 1.0;
    float k = (r * r) / 8.0;

    return n_dot_x / max(n_dot_x * (1.0 - k) + k, 0.0001);
}

// geometrySmith 是 Cook-Torrance BRDF 的 G 项。
// 它把两件事合在一起：
//   1. 从视线 V 看过去，多少微表面没有被别的微表面挡住；
//   2. 从光线 L 照过来，多少微表面能真正接收到光。
//
// Smith 模型假设这两侧遮挡可以相乘：
//   G = G1(N.V) * G1(N.L)
// 这里的 G1 由上面的 Schlick-GGX 近似给出。
float geometrySmith(vec3 normal, vec3 view_dir, vec3 light_dir, float roughness) {
    float n_dot_v = max(dot(normal, view_dir), 0.0);
    float n_dot_l = max(dot(normal, light_dir), 0.0);

    // Smith 几何项把视线方向和光线方向的微表面遮蔽相乘。
    return geometrySchlickGGX(n_dot_v, roughness) * geometrySchlickGGX(n_dot_l, roughness);
}

vec3 environmentColor(vec3 direction) {
    float t = clamp(direction.z * 0.5 + 0.5, 0.0, 1.0);
    return mix(ground_color_specular_intensity.rgb, sky_color_diffuse_intensity.rgb, t);
}

vec3 safeNormalize(vec3 v, vec3 fallback) {
    float len2 = dot(v, v);
    return len2 > 1e-8 ? v * inversesqrt(len2) : fallback;
}

vec3 worldToIblDirection(vec3 direction) {
    return safeNormalize(direction, vec3(0.0, 1.0, 0.0));
}

vec3 surfaceNormal() {
    vec3 normal = safeNormalize(world_normal, vec3(0.0, 0.0, 1.0));
    if (material_has_normal_texture == 0) {
        return normal;
    }

    vec3 tangent = vec3(1.0, 0.0, 0.0);
    vec3 bitangent = vec3(0.0, 1.0, 0.0);
    if (dot(world_tangent.xyz, world_tangent.xyz) > 1e-8) {
        tangent = safeNormalize(world_tangent.xyz - normal * dot(normal, world_tangent.xyz), tangent);
        bitangent = safeNormalize(cross(normal, tangent) * (world_tangent.w < 0.0 ? -1.0 : 1.0), bitangent);
    } else {
        vec3 position_dx = dFdx(world_position);
        vec3 position_dy = dFdy(world_position);
        vec2 uv_dx = dFdx(tex_coord);
        vec2 uv_dy = dFdy(tex_coord);
        tangent = safeNormalize(position_dx * uv_dy.t - position_dy * uv_dx.t, tangent);
        tangent = safeNormalize(tangent - normal * dot(normal, tangent), vec3(1.0, 0.0, 0.0));
        bitangent = safeNormalize(-cross(normal, tangent), bitangent);
    }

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
    // diffuse 不使用 H.V 的瞬时 Fresnel，否则 view_dir 接近 -light_dir 时会出现黑色反高光。
    vec3 diffuse = (vec3(1.0) - f0) * (1.0 - metallic) * albedo / PI;

    direct_specular = specular * radiance * n_dot_l;
    return (diffuse + specular) * radiance * n_dot_l;
}

vec3 applyExposure(vec3 color, float exposure) {
    return color * pow(2.0, exposure);
}

vec3 reinhardToneMap(vec3 color) {
    return color / (color + vec3(1.0));
}

vec3 linearToSrgb(vec3 color) {
    return pow(clamp(color, 0.0, 1.0), vec3(1.0 / 2.2));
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

    vec3 normal = surfaceNormal();
    vec3 light_dir = normalize(-light_direction.xyz);
    vec3 view_dir = normalize(camera_position.xyz - world_position);

    // 电介质 F0 约为 0.04；金属的 F0 使用 albedo 作为镜面基色。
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

    vec3 ibl_normal = worldToIblDirection(normal);
    vec3 irradiance = texture(diffuse_irradiance_cubemap, ibl_normal).rgb;
    vec3 diffuse_ambient = irradiance * albedo * (1.0 - metallic) * sky_color_diffuse_intensity.a;
    vec3 reflection_dir = reflect(-view_dir, normal);
    vec3 ibl_reflection_dir = worldToIblDirection(reflection_dir);
    float specular_lod = clamp(roughness, 0.0, 1.0) * ibl_specular_lod.x;
    vec3 prefiltered_specular = textureLod(specular_prefiltered_cubemap, ibl_reflection_dir, specular_lod).rgb;
    vec2 specular_brdf = texture(specular_brdf_lut, vec2(n_dot_v, roughness)).rg;
    vec3 specular_weight = f0 * specular_brdf.x + specular_brdf.y;
    vec3 prefiltered_specular_f0 = prefiltered_specular * f0;
    vec3 specular_ambient = prefiltered_specular * specular_weight * ground_color_specular_intensity.a;
    float occlusion = 1.0;
    if (material_has_occlusion_texture != 0) {
        float ambient_occlusion = texture(occlusion_texture, tex_coord).r;
        occlusion = mix(1.0, ambient_occlusion, material_occlusion_strength);
    }
    vec3 ambient = (diffuse_ambient + specular_ambient) * occlusion;
    vec3 emissive = material_emissive_factor.rgb;
    if (material_has_emissive_texture != 0) {
        emissive *= texture(emissive_texture, tex_coord).rgb;
    }
    vec3 direct_specular = directional_direct_specular + point_direct_specular;
    int pbr_debug_mode = int(pbr_debug.x + 0.5);
    if (writePbrDebugColor(
            pbr_debug_mode,
            direct_specular,
            diffuse_ambient,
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

    // color = applyExposure(color, 1.0/2.2);
    // color = reinhardToneMap(color);
    // color = linearToSrgb(color);

    out_color = vec4(color, base_color.a);
}
