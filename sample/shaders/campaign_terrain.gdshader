shader_type spatial;
render_mode cull_disabled;

uniform float drift = 0.0;
uniform vec4 grass_color : source_color = vec4(0.28, 0.52, 0.20, 1.0);
uniform vec4 dirt_color : source_color = vec4(0.50, 0.36, 0.18, 1.0);

float hash(vec2 p) {
	return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453);
}

float noise(vec2 p) {
	vec2 i = floor(p);
	vec2 f = fract(p);
	float a = hash(i);
	float b = hash(i + vec2(1.0, 0.0));
	float c = hash(i + vec2(0.0, 1.0));
	float d = hash(i + vec2(1.0, 1.0));
	vec2 u = f * f * (3.0 - 2.0 * f);
	return mix(mix(a, b, u.x), mix(c, d, u.x), u.y);
}

void fragment() {
	vec3 world = (INV_VIEW_MATRIX * vec4(VERTEX, 1.0)).xyz;
	float h = clamp((world.y + 1.2) / 4.4, 0.0, 1.0);
	vec3 base = mix(dirt_color.rgb, grass_color.rgb, smoothstep(0.08, 0.28, h));
	vec2 uv = world.xz * 0.085 + vec2(drift, drift * 0.35);
	float n = noise(uv) * 0.65 + noise(uv * 2.3) * 0.35;
	float shade = smoothstep(0.42, 0.72, n);
	ALBEDO = base * (1.0 - shade * 0.28);
	ROUGHNESS = 0.94;
}
