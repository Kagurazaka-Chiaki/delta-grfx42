struct CubeVertexInput {
    float2 position : POSITION;
    float3 color : COLOR0;
};

struct CubeVertexOutput {
    float3 color : COLOR0;
    float4 position : SV_Position;
};

[shader("vertex")]
CubeVertexOutput VSMain(CubeVertexInput input) {
    CubeVertexOutput output;
    output.color = input.color;
    output.position = float4(input.position, 0.0, 1.0);
    return output;
}

[shader("fragment")]
float4 PSMain(CubeVertexOutput input) : SV_Target {
    return float4(input.color, 1.0);
}
