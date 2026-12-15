// HorrorWarm.hlsl -- (horror) LANTERN LIGHT AND THE DIM TOWN.
// On a dark level the world pixels near a lit lantern are multiplied by a warm tint, so its light looks like a flame's and not
// plain white. In the town (c10.w) the whole world is darkened to what is left of the daylight (c10.rgb), except that the
// bright warm things in the art (lit windows, the light from a doorway or the forge) keep more of their glow, and a lantern
// brings the daylight back around it, warm. Multiplying keeps black black.
// The driver is dx_utility.cpp HorrorWarm_Present; which lanterns shine, and how far, comes from HorrorDark.cpp.
// WORLD pixels only (the world/UI mask, same test as FlameGlow.hlsl): panels, text and the cursor keep their colors.
//
// s0 = frame copy (point, clamp), s1 = world/UI mask (linear; m / (80/255) = 0..1 world weight)
// c0 = xy game resolution, z number of lanterns
// c1 .. c8 = the lanterns: xy center (screen game px), z radius across, w radius up and down
// c9 = the tint of lantern light, rgb
// c10 = rgb daylight left in town, w 1 in the dim town
sampler2D frame : register(s0);
sampler2D mask : register(s1);
float4 g : register(c0);
float4 lamp[8] : register(c1);
float4 tint : register(c9);
float4 town : register(c10);

float4 main_horrorwarm(float2 uv : TEXCOORD0) : COLOR
{
	float3 c = tex2D(frame, uv).rgb;
	float worldW = saturate(tex2D(mask, uv).r * (255.0 / 80.0));
	if (worldW <= 0.0)
		return float4(c, 1.0);
	float2 px = uv * g.xy;
	float warm = 0.0;	// dark levels: full over the inner part, fading out to the rim
	float pool = 0.0;	// town: a softer edge, as the light itself is what shows
	[loop] for (int i = 0; i < 8; ++i)
	{
		if (i >= g.z)
			break;
		float2 d = (px - lamp[i].xy) / lamp[i].zw;
		float r2 = dot(d, d);
		if (r2 < 1.0)
		{
			warm = max(warm, saturate((1.0 - r2) * 1.6));
			pool = max(pool, smoothstep(0.0, 1.0, saturate((1.0 - r2) * 1.25)));
		}
	}
	float3 light;
	if (town.w > 0.5)
	{
		// how much this pixel is a glow of its own: bright and clearly orange or yellow
		float glow = smoothstep(0.35, 0.75, c.r) * smoothstep(0.45, 0.7, (c.r - c.b) / max(c.r, 0.001));
		float3 dim = lerp(town.rgb, saturate(town.rgb + 0.35), glow);
		light = lerp(dim, tint.rgb, pool);
	}
	else
		light = lerp(float3(1.0, 1.0, 1.0), tint.rgb, warm);
	return float4(saturate(c * lerp(float3(1.0, 1.0, 1.0), light, worldW)), 1.0);
}
