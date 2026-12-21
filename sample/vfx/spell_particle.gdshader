shader_type spatial;
render_mode unshaded, cull_disabled, depth_draw_never, blend_add;

uniform sampler2D albedo_tex : source_color, filter_linear_mipmap;
uniform vec4 tint : source_color = vec4(1.0);
uniform float energy = 1.6;

void vertex() {
	MODELVIEW_MATRIX = VIEW_MATRIX * mat4(INV_VIEW_MATRIX[0], INV_VIEW_MATRIX[1], INV_VIEW_MATRIX[2], MODEL_MATRIX[3]);
}

void fragment() {
	vec4 tex = texture(albedo_tex, UV);
	float lum = max(tex.r, max(tex.g, tex.b));
	float mask = lum * tex.a;
	ALBEDO = tex.rgb * tint.rgb * energy * mask;
	ALPHA = mask * tint.a;
}
