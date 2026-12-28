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

[[vk::binding(2,0)]] Sampler2D samplerColor;

[shader("fragment")]
float4 fragmentMain(VSOutput input)
{
    float4 color = samplerColor.Sample(input.UV);
	return float4(color.rgb, 1.0);
}