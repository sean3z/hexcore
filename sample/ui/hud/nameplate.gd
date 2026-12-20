extends Node3D

var caption: Label3D
var hp_bar: MeshInstance3D
var hp_fill: MeshInstance3D

func _ready() -> void:
	_bind()

func _bind() -> void:
	if caption == null:
		caption = get_node_or_null("Caption")
	if hp_bar == null:
		hp_bar = get_node_or_null("HpBar")
	if hp_fill == null:
		hp_fill = get_node_or_null("HpFill")

func apply_caption(text: String) -> void:
	_bind()
	if caption != null:
		caption.text = text

func apply_hp(ratio: float) -> void:
	_bind()
	if hp_fill == null:
		return
	var clamped: float = clamp(ratio, 0.0, 1.0)
	hp_fill.scale = Vector3(clamped, 1.0, 1.0)
	hp_fill.position.x = -0.43 * (1.0 - clamped)

func place(height: float) -> void:
	_bind()
	if caption != null:
		caption.position = Vector3(0.0, height + 0.28, 0.0)
	if hp_bar != null:
		hp_bar.position = Vector3(0.0, height + 0.08, 0.0)
	if hp_fill != null:
		hp_fill.position = Vector3(hp_fill.position.x, height + 0.08, 0.0)

func apply_colors(label_color: Color, bar_color: Color, fill_color: Color) -> void:
	_bind()
	if caption != null:
		caption.modulate = label_color
	if hp_bar != null:
		_paint(hp_bar, bar_color)
	if hp_fill != null:
		_paint(hp_fill, fill_color)

func _paint(mesh: MeshInstance3D, color: Color) -> void:
	var mat := mesh.material_override as StandardMaterial3D
	if mat == null:
		mat = StandardMaterial3D.new()
		mat.roughness = 0.72
		mesh.material_override = mat
	mat.albedo_color = color
