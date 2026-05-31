struct TriangleVertexInput {
    float3 position : POSITION;
    float3 color : COLOR0;
};

struct TriangleVertexOutput {
    float3 color : COLOR0;
    float4 position : SV_Position;
};

[shader("vertex")]
TriangleVertexOutput VSMain(TriangleVertexInput input) {
    TriangleVertexOutput output;
    output.color = input.color;
    output.position = float4(input.position, 1.0);
    return output;
}

[shader("fragment")]
float4 PSMain(TriangleVertexOutput input) : SV_Target {
    return float4(1.0, 0.5, 0.2, 1.0);
}
