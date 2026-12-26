shader_type spatial;
render_mode unshaded, cull_disabled, depth_draw_never, blend_mix;

uniform sampler2D albedo_tex : source_color, filter_linear_mipmap;
uniform vec4 tint : source_color = vec4(1.0);
uniform float use_texture = 1.0;

void fragment() {
	vec4 tex = texture(albedo_tex, UV);
	float lum = max(tex.r, max(tex.g, tex.b));
	float mask = mix(1.0, lum, use_texture);
	ALBEDO = tint.rgb * mix(vec3(1.0), tex.rgb, use_texture);
	ALPHA = tint.a * mask;
}
