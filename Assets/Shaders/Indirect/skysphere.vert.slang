/* Copyright (c) 2025, Sascha Willems
 *
 * SPDX-License-Identifier: MIT
 *
 */

struct VSInput
{
    [[vk::location(0)]] float4 Pos;
    [[vk::location(2)]] float2 UV;
};

struct VSOutput
{
    float4 Pos : SV_POSITION;
    float2 UV;
};

struct TransformsReference
{
    float4x4 projection;
    float4x4 modelview;
};

[shader("vertex")]
VSOutput vertexMain(VSInput input, TransformsReference* transformsReference)
{
    VSOutput output;
    output.UV = input.UV;
    // Skysphere always at center, only use rotation part of modelview matrix
    TransformsReference transforms = *transformsReference;
    output.Pos = mul(transforms.projection, float4(mul((float3x3)transforms.modelview, input.Pos.xyz), 1));
    return output;
}
