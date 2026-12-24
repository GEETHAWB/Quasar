// triangle.slang
struct VSOutput
{
    float4 position : SV_Position;
    float3 color    : COLOR;
};

struct PushConstants 
{
    float2 offset;
    float3 color;
};

[[vk::push_constant]]
PushConstants push;


[shader("vertex")]
VSOutput vertexMain(uint vertexID : SV_VulkanVertexID)
{
    static const float2 positions[3] = { float2(0.0, -0.5), float2(0.5, 0.5), float2(-0.5, 0.5) };
    
    VSOutput output;
    
    output.position = float4(positions[vertexID] + push.offset, 0.0, 1.0);
    output.color = push.color;
    return output;
}

[shader("fragment")]
float4 fragmentMain(VSOutput input) : SV_Target
{
    return float4(push.color, 1.0);
}
