
struct UniformBuffer {
    column_major float4x4 view;
    column_major float4x4 proj;
};
[[vk::binding(0,0)]] ConstantBuffer<UniformBuffer> ubo;


struct PushConstants{
    column_major float4x4 model;
};
[[vk::push_constant]] ConstantBuffer<PushConstants> push;

struct VSInput{
    [[vk::location(0)]] float3 inPosition;
    [[vk::location(1)]] float3 color;
};

struct VSOutput{
    float4 position: SV_Position;
    float3 color: COLOR0;
};

[shader("vertex")]
VSOutput vertMain(VSInput input){
    VSOutput output;
    
    float4 worldPos = mul(push.model, float4(input.inPosition, 1.0));
    float4 viewPos = mul(ubo.view, worldPos);
    output.position = mul(ubo.proj, viewPos);

    output.color = input.color;

    return output;

}

[shader("fragment")]
float4 fragMain(VSOutput input) : SV_TARGET{
    return float4(input.color, 1.0);
}

