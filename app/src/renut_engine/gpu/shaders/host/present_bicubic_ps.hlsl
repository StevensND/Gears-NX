// gears-nx (2026-11-21, gears_present_bicubic): present_ps.hlsl's scan-out with bicubic Catmull-Rom sampling, for a frame
// smaller than the screen (the main menu at gears_menu_render_height): sharper than one bilinear sample, five bilinear
// samples a pixel (ui_upscale_bicubic_ps.hlsl's form). The source's size is read from the texture itself; the gamma
// steps are present_ps.hlsl's.
#include "utility.hlsli"

struct PSInput
{
    float4 position : SV_Position;
    float2 uv : TEXCOORD0;
};

float4 main(PSInput input) : SV_Target0
{
    Texture2D<float4> source = g_Textures[NonUniformResourceIndex(g_Push.textureIndex)];
    SamplerState linearClamp = g_Samplers[g_Push.samplerIndex];
    float width, height;
    source.GetDimensions(width, height);
    const float2 size = float2(width, height);
    const float2 texel = 1.0 / size;
    const float2 samplePos = input.uv * size;
    const float2 texPos1 = floor(samplePos - 0.5) + 0.5;
    const float2 f = samplePos - texPos1;
    const float2 w0 = f * (-0.5 + f * (1.0 - 0.5 * f));
    const float2 w1 = 1.0 + f * f * (-2.5 + 1.5 * f);
    const float2 w2 = f * (0.5 + f * (2.0 - 1.5 * f));
    const float2 w3 = f * f * (-0.5 + 0.5 * f);
    const float2 w12 = w1 + w2;
    const float2 texPos0 = (texPos1 - 1.0) * texel;
    const float2 texPos3 = (texPos1 + 2.0) * texel;
    const float2 texPos12 = (texPos1 + w2 / w12) * texel;

    float4 color = source.SampleLevel(linearClamp, float2(texPos12.x, texPos0.y), 0) * (w12.x * w0.y);
    color += source.SampleLevel(linearClamp, float2(texPos0.x, texPos12.y), 0) * (w0.x * w12.y);
    color += source.SampleLevel(linearClamp, texPos12, 0) * (w12.x * w12.y);
    color += source.SampleLevel(linearClamp, float2(texPos3.x, texPos12.y), 0) * (w3.x * w12.y);
    color += source.SampleLevel(linearClamp, float2(texPos12.x, texPos3.y), 0) * (w12.x * w3.y);
    const float weight = w12.x * w0.y + w0.x * w12.y + w12.x * w12.y + w3.x * w12.y + w12.x * w3.y;
    color /= weight;

    // present_ps.hlsl's gamma: param0 the output exponent (exactly 1 skips the pow), param1 the ramp's slot (1: identity).
    color.rgb = saturate(color.rgb);
    if (g_Push.param0 != 1.0)
        color.rgb = pow(color.rgb, abs(g_Push.param0));
    const uint ramp = asuint(g_Push.param1);
    if (ramp == 1u)
    {
        const uint3 v = uint3(round(saturate(color.rgb) * 1023.0));
        color.rgb = float3((min(v, 1023u) * 510u + 1023u) / 2046u) / 255.0;
    }
    else if (ramp != 0u)
    {
        const int3 v = int3(round(saturate(color.rgb) * 1023.0));
        color.r = g_Textures[NonUniformResourceIndex(ramp)].Load(int3(v.r, 0, 0)).r;
        color.g = g_Textures[NonUniformResourceIndex(ramp)].Load(int3(v.g, 0, 0)).g;
        color.b = g_Textures[NonUniformResourceIndex(ramp)].Load(int3(v.b, 0, 0)).b;
    }
    return float4(color.rgb, 1.0);
}
