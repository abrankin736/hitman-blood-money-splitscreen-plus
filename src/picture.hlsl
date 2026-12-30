// The picture controls (picture.h). By tools/shader.py into picture.inc.
sampler2D pic : register(s0);
float4 size : register(c0);  // how far away the neighbours are (x, y), sharpness
float4 how : register(c1);   // 1 / brightness, contrast, saturation

float4 main(float2 at : TEXCOORD0) : COLOR {
    float3 c = tex2D(pic, at).rgb;
    float3 l = tex2D(pic, at - float2(size.x, 0)).rgb, r = tex2D(pic, at + float2(size.x, 0)).rgb;
    float3 u = tex2D(pic, at - float2(0, size.y)).rgb, d = tex2D(pic, at + float2(0, size.y)).rgb;
    // never beyond the neighbours, so no bright seams along the edges
    float3 low = min(c, min(min(l, r), min(u, d))), high = max(c, max(max(l, r), max(u, d)));
    c = clamp(c + (c - (l + r + u + d) * 0.25) * size.z, low, high);
    c = pow(max(c, 0.0001), how.x);
    c = (c - 0.5) * how.y + 0.5;
    c = lerp(dot(c, float3(0.299, 0.587, 0.114)), c, how.z);
    return float4(c, 1);
}
