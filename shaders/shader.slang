
struct VSInput {
    [[vk::location(0)]] float3 inPosition;
    [[vk::location(1)]] float3 inColor;
    [[vk::location(2)]] float2 inTexCoord;
};

struct UniformBuffer {
    column_major float4x4 model;
    column_major float4x4 view;
    column_major float4x4 proj;
};
[[vk::binding(0,0)]] ConstantBuffer<UniformBuffer> ubo;

struct VSOutput {
    float4 pos: SV_Position;
    float3 fragColor;
    float2 fragTexCoord;
};

[[vk::binding(0,1)]] Sampler2D texture;

[shader("vertex")]
VSOutput vertMain(VSInput input) {
    VSOutput output;
    output.pos = mul(ubo.proj, mul(ubo.view, mul(ubo.model, float4(input.inPosition, 1.0))));
    output.fragColor = input.inColor;
    output.fragTexCoord = input.inTexCoord;
    return output;
}


[shader("fragment")]
float4 fragMain(VSOutput vertIn) : SV_TARGET {
    return texture.Sample(vertIn.fragTexCoord); 
    //return float4(vertIn.fragColor, 1.0);
}
