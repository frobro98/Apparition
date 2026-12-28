/* Copyright (c) 2026, Sascha Willems
 *
 * SPDX-License-Identifier: MIT
 *
 */

struct VSInput
{
    [[vk::location(0)]] float3 Pos;
    [[vk::location(1)]] float3 Normal;
    [[vk::location(2)]] float2 UV;
    [[vk::location(3)]] float3 Color;
};

struct VSOutput
{
    float4 Pos : SV_POSITION;
    float3 Normal;
    float3 Color;
    float2 UV;
    nointerpolation int InstanceIndex;
};

struct ModelData
{
    float4 pos;
    float4 color;
};

struct MatrixReference
{
    float4x4 mvp;
    uint samplerIndex;
    uint imageHeapIndexOffset;
};

[require(spvDescriptorHeapEXT, nonuniformqualifier)]
[shader("vertex")]
VSOutput vertexMain(VSInput input, uint InstanceIndex: SV_VulkanInstanceID, MatrixReference *matrixReference)
{
    // StructuredBuffer<ModelData> sbInstanceData = StructuredBuffer<ModelData>.Handle(uint2(NonUniformResourceIndex(InstanceIndex), 0));
    // ModelData instanceData = sbInstanceData[0];
    StructuredBuffer<ModelData> sbInstanceData = ResourceDescriptorHeap[NonUniformResourceIndex(InstanceIndex)];
    ModelData instanceData = sbInstanceData[0];

    VSOutput output;
    MatrixReference uniformData = *matrixReference;
    float3 localPos = input.Pos * 0.25f + instanceData.pos.xyz;

    output.Normal = input.Normal;
    output.Color = instanceData.color.rgb;
    output.UV = input.UV;
    output.Pos = mul(uniformData.mvp, float4(localPos, 1.0));
    output.InstanceIndex = int(InstanceIndex);
    return output;
}
