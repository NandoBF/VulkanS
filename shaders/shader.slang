
struct VSInput {
    [[vk::location(0)]] float3 inPosition;
    [[vk::location(1)]] float3 inColor;
    [[vk::location(2)]] float3 inNormal;
    [[vk::location(3)]] float2 inTexCoord;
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
    float3 fragNormal;
    float2 fragTexCoord;
};

[[vk::binding(0,1)]] Sampler2D texture;

[shader("vertex")]
VSOutput vertMain(VSInput input) {
    VSOutput output;
    output.pos = mul(ubo.proj, mul(ubo.view, mul(ubo.model, float4(input.inPosition, 1.0))));
    output.fragColor = input.inColor;
    output.fragTexCoord = input.inTexCoord;
    output.fragNormal = input.inNormal;
    return output;
}


[shader("fragment")]
float4 fragMain(VSOutput vertIn) : SV_TARGET {
    //return float4(normalize(vertIn.fragNormal) * 0.5 + 0.5, 1.0);
    // sun
    float3 lightDir = normalize(float3(1.0, 1.0, 1.0));

    // sample texture
    float4 objectColor = texture.Sample(vertIn.fragTexCoord);

    // Calculate diffuse
    float3 normal = normalize(vertIn.fragNormal);
    float diff = max(dot(normal, lightDir), 0.0);
    
    float ambient = 0.1;

    float3 finalColor = objectColor.rgb * (diff + ambient);

    return float4(finalColor, objectColor.a); 
    //return float4(vertIn.fragColor, 1.0);
}
