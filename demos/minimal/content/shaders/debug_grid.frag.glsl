#version 450 core

layout(location = 0) in vec2 ndc_position;

layout(location = 0) out vec4 out_color;

layout(location = 0) uniform mat4 u_view_projection;

const float kMinorStep = 1.0;
const float kMajorStep = 5.0;
const vec3 kGridMinorColor = vec3(0.22);
const vec3 kGridMajorColor = vec3(0.42);
const vec3 kAxisXColor = vec3(0.48, 0.12, 0.12);
const vec3 kAxisYColor = vec3(0.12, 0.42, 0.12);
const vec3 kAxisZColor = vec3(0.0, 0.35, 1.0);

vec3 worldAtNdcDepth(float ndc_depth) {
    vec4 world = inverse(u_view_projection) * vec4(ndc_position, ndc_depth, 1.0);
    return world.xyz / world.w;
}

float gridLine(vec2 position, float step) {
    vec2 grid = abs(fract(position / step - 0.5) - 0.5) / max(fwidth(position / step), vec2(0.0001));
    return 1.0 - clamp(min(grid.x, grid.y), 0.0, 1.0);
}

float axisLine(float coordinate) {
    return 1.0 - clamp(abs(coordinate) / max(fwidth(coordinate), 0.0001), 0.0, 1.0);
}

float zAxisLine(vec3 near_world, vec3 ray, out vec3 axis_position) {
    vec2 ray_xy = ray.xy;
    float ray_xy_length_squared = dot(ray_xy, ray_xy);
    if (ray_xy_length_squared < 0.00000001) {
        axis_position = vec3(0.0);
        return 0.0;
    }

    float t = clamp(-dot(near_world.xy, ray_xy) / ray_xy_length_squared, 0.0, 1.0);
    vec3 closest_ray_position = near_world + ray * t;
    axis_position = vec3(0.0, 0.0, closest_ray_position.z);

    float axis_distance = length(closest_ray_position.xy);
    return 1.0 - clamp(axis_distance / max(fwidth(axis_distance), 0.0001), 0.0, 1.0);
}

void main() {
    vec3 near_world = worldAtNdcDepth(-1.0);
    vec3 far_world = worldAtNdcDepth(1.0);
    vec3 ray = far_world - near_world;

    vec3 world_position = vec3(0.0);
    float coverage = 0.0;
    vec3 color = kGridMinorColor;

    if (abs(ray.z) >= 0.00001) {
        float t = -near_world.z / ray.z;
        if (t >= 0.0 && t <= 1.0) {
            vec3 ground_position = near_world + ray * t;
            vec2 grid_position = ground_position.xy;

            float minor = gridLine(grid_position, kMinorStep);
            float major = gridLine(grid_position, kMajorStep);
            float x_axis = axisLine(grid_position.y);
            float y_axis = axisLine(grid_position.x);

            coverage = max(max(minor * 0.42, major * 0.75), max(x_axis, y_axis));
            world_position = ground_position;

            if (major > minor) {
                color = kGridMajorColor;
            }
            if (x_axis > max(y_axis, 0.35)) {
                color = kAxisXColor;
            } else if (y_axis > 0.35) {
                color = kAxisYColor;
            }
        }
    }

    vec3 z_axis_position;
    float z_axis = zAxisLine(near_world, ray, z_axis_position);
    if (z_axis > max(coverage, 0.35)) {
        coverage = z_axis;
        color = kAxisZColor;
        world_position = z_axis_position;
    }

    vec4 clip = u_view_projection * vec4(world_position, 1.0);
    float ndc_depth = clip.z / clip.w;
    if (coverage <= 0.01 || clip.w <= 0.0 || ndc_depth < -1.0 || ndc_depth > 1.0) {
        discard;
    }

    gl_FragDepth = ndc_depth * 0.5 + 0.5;
    out_color = vec4(color * coverage, 1.0);
}
