/* Copyright (c) 2026, Sascha Willems
 *
 * SPDX-License-Identifier: MIT
 *
 */

struct VSOutput
{
    float4 Pos : SV_POSITION;
    float3 Normal;
    float3 Color;
    float2 UV;
    nointerpolation int InstanceIndex;
};

struct MatrixReference
{
    float4x4 mvp;
    uint samplerIndex;
    uint imageHeapIndexOffset;
};

[require(spvDescriptorHeapEXT)]
[shader("fragment")]
float4 fragmentMain(VSOutput input, MatrixReference* matrixReference)
{
    MatrixReference uniformData = *matrixReference;
 
    //Texture2D texture = Texture2D.Handle(uint2(uniformData.imageHeapIndexOffset + uint(input.InstanceIndex), 0));
    //SamplerState sampler = SamplerState.Handle(uint2(uniformData.samplerIndex, 0));

    Texture2D texture = ResourceDescriptorHeap[uniformData.imageHeapIndexOffset + uint(input.InstanceIndex)];
    SamplerState sampler = SamplerDescriptorHeap[uniformData.samplerIndex];

    return texture.Sample(sampler, input.UV) * float4(input.Color, 1.0);
}