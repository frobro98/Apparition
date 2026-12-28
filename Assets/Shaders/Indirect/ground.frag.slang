/* Copyright (c) 2025, Sascha Willems
 *
 * SPDX-License-Identifier: MIT
 *
 */

struct VSOutput
{
    float4 Pos : SV_POSITION;
    float2 UV;
};

//[[vk::binding(2,0)]] Sampler2D samplerColor;

static const uint groundIndex = 0;

[shader("fragment")]
float4 fragmentMain(VSOutput input)
{
    Texture2D groundTexture = ResourceDescriptorHeap[groundIndex];
    SamplerState sampler = SamplerDescriptorHeap[groundIndex];

    float4 color = groundTexture.Sample(sampler, input.UV);
	return float4(color.rgb, 1.0);
}