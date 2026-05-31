struct PrimitiveVertexInput {
    float3 position : POSITION;
    float3 normal : NORMAL;
    float2 tex_coord : TEXCOORD0;
};

struct PrimitiveVertexOutput {
    float2 tex_coord : TEXCOORD0;
    float4 position : SV_Position;
};

layout(binding = 0) cbuffer ViewUniformBlock {
    float4x4 view;
    float4x4 projection;
    float4x4 view_projection;
};

layout(binding = 1) cbuffer PrimitiveUniformBlock {
    float4x4 local_to_world;
    float4 material_base_color;
    int material_has_base_color_texture;
    float material_metallic_factor;
    float material_roughness_factor;
};

Sampler2D base_color_texture;

[shader("vertex")]
PrimitiveVertexOutput VSMain(PrimitiveVertexInput input) {
    PrimitiveVertexOutput output;
    output.tex_coord = input.tex_coord;
    output.position = mul(mul(float4(input.position, 1.0), local_to_world), view_projection);
    return output;
}

[shader("fragment")]
float4 PSMain(PrimitiveVertexOutput input) : SV_Target {
    float4 texture_color = material_has_base_color_texture != 0
        ? base_color_texture.Sample(input.tex_coord)
        : float4(1.0, 1.0, 1.0, 1.0);
    return material_base_color * texture_color;
}
