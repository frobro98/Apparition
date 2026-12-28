/* Copyright (c) 2025, Sascha Willems
 *
 * SPDX-License-Identifier: MIT
 *
 */

struct VSInput
{
   float4 Pos;
   float3 Normal;
   float2 UV;
   float3 Color;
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
VSOutput vertexMain(VSInput input, TransformsReference *transformsReference)
{
    VSOutput output;
    output.UV = input.UV * 32.0;

    TransformsReference transforms = *transformsReference;
    output.Pos = mul(transforms.projection, mul(transforms.modelview, float4(input.Pos.xyz, 1.0)));
    return output;
}
