// gears-nx (2026-11-19; named gears_view_fp10_decode_ps on 2026-11-27, when the base took asura-nx's own
// view_fp10_decode_ps, a shader of five modes): the other way of view_fp10_encode_ps (draw.cpp, SyncColorViewLocked). Gears of War saves its
// lit scene through a 2_10_10_10 view of the EDRAM, frees the EDRAM for a shadow map, copies the scene back through the
// same 2_10_10_10 view and draws the next light's pass additively through a 2_10_10_10_FLOAT view of that EDRAM: on the
// console the light reads the copied words as 7e3 floats. Here the views are separate host targets, so the 10-bit unorm
// words of the 2_10_10_10 target are decoded into the floats the 7e3 one holds. The pixel plus g_Push.translate is the
// source texel; present_vs draws the fullscreen triangle.
#include "utility.hlsli"

// A 7e3 float from its 10 bits: 3 bits of exponent, 7 of mantissa; denormal (exponent 0) below 0.25.
float Decode7e3(float word)
{
    const uint code = uint(clamp(word, 0.0, 1.0) * 1023.0 + 0.5);
    const uint exponent = code >> 7;
    const uint mantissa = code & 127u;
    if (exponent == 0u)
        return float(mantissa) / 512.0;
    return (1.0 + float(mantissa) / 128.0) * exp2(float(exponent) - 3.0);
}

float4 main(float4 position : SV_Position) : SV_Target0
{
    const int2 texel = int2(position.xy) + int2(g_Push.translate);
    const float4 c = g_Textures[NonUniformResourceIndex(g_Push.textureIndex)].Load(int3(texel, 0));
    return float4(Decode7e3(c.r), Decode7e3(c.g), Decode7e3(c.b), c.a);
}
