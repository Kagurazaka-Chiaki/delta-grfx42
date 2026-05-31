struct CubeGlVertexInput {
    float2 position : POSITION;
    float3 color : COLOR0;
};

struct CubeGlVertexOutput {
    float3 color : COLOR0;
    float4 position : SV_Position;
};

[shader("vertex")]
CubeGlVertexOutput VSMain(CubeGlVertexInput input) {
    CubeGlVertexOutput output;
    output.color = input.color;
    output.position = float4(input.position, 0.0, 1.0);
    return output;
}

[shader("fragment")]
float4 PSMain(CubeGlVertexOutput input) : SV_Target {
    return float4(input.color, 1.0);
}
