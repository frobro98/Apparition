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
    float3 UV;
    float3 ViewVec;
    float3 LightVec;
};

//[[vk::binding(1, 0)]]
//Sampler2DArray samplerArray;

static const uint plantsIndex = 0;

[shader("fragment")]
float4 fragmentMain(VSOutput input)
{
    Texture2DArray plantsArray = ResourceDescriptorHeap[plantsIndex];
    SamplerState sampler = SamplerDescriptorHeap[plantsIndex];

    float4 color = plantsArray.Sample(sampler, input.UV);

	if (color.a < 0.5)
	{
		clip(-1);
	}

	float3 N = normalize(input.Normal);
	float3 L = normalize(input.LightVec);
	float3 ambient = float3(0.65, 0.65, 0.65);
	float3 diffuse = max(dot(N, L), 0.0) * input.Color;
    return float4((ambient + diffuse) * color.rgb, 1.0);
}
