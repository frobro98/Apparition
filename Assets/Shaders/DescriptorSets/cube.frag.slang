/* Copyright (c) 2025, Sascha Willems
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
};

[[vk::binding(1, 0)]]
Sampler2D samplerColorMap;

[shader("fragment")]
float4 fragmentMain(VSOutput input)
{
    return samplerColorMap.Sample(input.UV) * float4(input.Color, 1.0);
}