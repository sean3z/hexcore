extends Node3D

const BAR_WIDTH := 1.12
const BAR_HEIGHT := 0.14
const TEX_W := 112
const TEX_H := 14
const OVERLAY_PRIORITY := 16

var caption: Label3D
var hp_text: Label3D
var hp_bar: MeshInstance3D
var hp_fill: MeshInstance3D
var bar_sprite: Sprite3D
var theme_res: Theme
var last_hp := 1
var last_max_hp := 1
var last_temp_hp := 0
var footprint := 1.0

func _ready() -> void:
	_bind()
	_ensure_theme()
	_ensure_sprite()
	_draw_on_top()
	_apply_theme_caption()

func _bind() -> void:
	if caption == null:
		caption = get_node_or_null("Caption")
	if hp_text == null:
		hp_text = get_node_or_null("HpText")
	if hp_bar == null:
		hp_bar = get_node_or_null("HpBar")
	if hp_fill == null:
		hp_fill = get_node_or_null("HpFill")
	if bar_sprite == null:
		bar_sprite = get_node_or_null("HpBillboard")

func _ensure_theme() -> void:
	theme_res = load("res://ui/theme_select.gd").load_active_theme()

func _draw_on_top() -> void:
	_bind()
	_ensure_sprite()
	if caption != null:
		caption.billboard = BaseMaterial3D.BILLBOARD_ENABLED
		caption.shaded = false
		caption.double_sided = true
		caption.no_depth_test = true
		caption.render_priority = OVERLAY_PRIORITY + 1
		caption.sorting_offset = 8.0
		caption.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
		caption.vertical_alignment = VERTICAL_ALIGNMENT_CENTER
		caption.autowrap_mode = TextServer.AUTOWRAP_OFF
		caption.width = 2048.0
	_ensure_hp_text()
	if hp_text != null:
		hp_text.billboard = BaseMaterial3D.BILLBOARD_ENABLED
		hp_text.shaded = false
		hp_text.double_sided = true
		hp_text.no_depth_test = true
		hp_text.render_priority = OVERLAY_PRIORITY + 1
		hp_text.sorting_offset = 8.0
		hp_text.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
		hp_text.vertical_alignment = VERTICAL_ALIGNMENT_CENTER
		hp_text.autowrap_mode = TextServer.AUTOWRAP_OFF
		hp_text.width = 2048.0
	if bar_sprite != null:
		bar_sprite.billboard = BaseMaterial3D.BILLBOARD_ENABLED
		bar_sprite.shaded = false
		bar_sprite.double_sided = true
		bar_sprite.no_depth_test = true
		bar_sprite.render_priority = OVERLAY_PRIORITY
		bar_sprite.sorting_offset = 8.0

func draws_on_top() -> bool:
	_bind()
	_ensure_sprite()
	_draw_on_top()
	if caption == null or not caption.no_depth_test:
		return false
	if hp_text == null or not hp_text.no_depth_test:
		return false
	if bar_sprite == null or not bar_sprite.no_depth_test:
		return false
	return caption.render_priority >= OVERLAY_PRIORITY and bar_sprite.render_priority >= OVERLAY_PRIORITY

func _ensure_hp_text() -> void:
	_bind()
	if hp_text == null:
		hp_text = Label3D.new()
		hp_text.name = "HpText"
		add_child(hp_text)

func _ensure_sprite() -> void:
	_bind()
	if hp_bar != null:
		hp_bar.visible = false
	if hp_fill != null:
		hp_fill.visible = false
	if bar_sprite == null:
		bar_sprite = Sprite3D.new()
		bar_sprite.name = "HpBillboard"
		add_child(bar_sprite)
	bar_sprite.billboard = BaseMaterial3D.BILLBOARD_ENABLED
	bar_sprite.shaded = false
	bar_sprite.double_sided = true
	bar_sprite.no_depth_test = true
	bar_sprite.render_priority = OVERLAY_PRIORITY
	bar_sprite.sorting_offset = 8.0
	bar_sprite.pixel_size = BAR_WIDTH / float(TEX_W)
	bar_sprite.centered = true

func _theme_label_color(name: String, fallback: Color) -> Color:
	_ensure_theme()
	if theme_res != null and theme_res.has_color(name, "Nameplate"):
		return theme_res.get_color(name, "Nameplate")
	return fallback

func _apply_theme_caption() -> void:
	_bind()
	_ensure_theme()
	if caption == null:
		return
	if theme_res != null and theme_res.has_font("font", "Nameplate"):
		caption.font = theme_res.get_font("font", "Nameplate")
	if theme_res != null and theme_res.has_font_size("font_size", "Nameplate"):
		caption.font_size = theme_res.get_font_size("font_size", "Nameplate")
	if theme_res != null and theme_res.has_constant("outline_size", "Nameplate"):
		caption.outline_size = theme_res.get_constant("outline_size", "Nameplate")
	caption.modulate = _theme_label_color("font_color", Color(0.95, 0.93, 0.86, 1))
	caption.outline_modulate = _theme_label_color("font_outline_color", Color(0.04, 0.03, 0.05, 1))
	_ensure_hp_text()
	if hp_text != null:
		if theme_res != null and theme_res.has_font("font", "Nameplate"):
			hp_text.font = theme_res.get_font("font", "Nameplate")
		hp_text.font_size = 28
		hp_text.outline_size = 6
		hp_text.modulate = _theme_label_color("font_color", Color(0.95, 0.93, 0.86, 1))
		hp_text.outline_modulate = _theme_label_color("font_outline_color", Color(0.04, 0.03, 0.05, 1))
		hp_text.pixel_size = 0.008

func apply_caption(text: String) -> void:
	_bind()
	_draw_on_top()
	_apply_theme_caption()
	if caption != null:
		caption.text = text

func apply_hp(ratio: float) -> void:
	apply_vitals(int(round(ratio * 100.0)), 100, 0)

func apply_vitals(hp: int, max_hp: int, temp_hp: int = 0) -> void:
	_bind()
	_ensure_theme()
	_ensure_sprite()
	_draw_on_top()
	last_hp = hp
	last_max_hp = max(1, max_hp)
	last_temp_hp = max(0, temp_hp)
	_ensure_hp_text()
	if hp_text != null:
		hp_text.text = "%d/%d" % [last_hp, last_max_hp]
	_paint_bar()

func set_footprint(width: float) -> void:
	footprint = clampf(width, 0.7, 1.6)
	_ensure_sprite()
	if bar_sprite != null:
		bar_sprite.pixel_size = (BAR_WIDTH * footprint) / float(TEX_W)

func place(height: float) -> void:
	_bind()
	_ensure_sprite()
	_draw_on_top()
	if caption != null:
		caption.position = Vector3(0.0, height + 0.42, 0.0)
	if bar_sprite != null:
		bar_sprite.position = Vector3(0.0, height + 0.16, 0.0)
	_ensure_hp_text()
	if hp_text != null:
		hp_text.position = Vector3(0.0, height + 0.02, 0.0)
	if hp_bar != null:
		hp_bar.visible = false
	if hp_fill != null:
		hp_fill.visible = false

func apply_colors(label_color: Color, _bar_color: Color, _fill_color: Color) -> void:
	_bind()
	_apply_theme_caption()
	if caption != null and (theme_res == null or not theme_res.has_color("font_color", "Nameplate")):
		caption.modulate = label_color
	_paint_bar()

func set_bar_visible(shown: bool) -> void:
	_ensure_sprite()
	if bar_sprite != null:
		bar_sprite.visible = shown

func set_shown(shown: bool) -> void:
	visible = shown
	_bind()
	if caption != null:
		caption.visible = shown
	_ensure_hp_text()
	if hp_text != null:
		hp_text.visible = shown
	set_bar_visible(shown)

func _theme_color(name: String, fallback: Color) -> Color:
	_ensure_theme()
	if theme_res != null and theme_res.has_color(name, "HealthBar"):
		return theme_res.get_color(name, "HealthBar")
	return fallback

func _backing_color() -> Color:
	_ensure_theme()
	if theme_res != null and theme_res.has_color("backing_color", "HealthBar"):
		return theme_res.get_color("backing_color", "HealthBar")
	if theme_res != null and theme_res.has_stylebox("panel", "HealthBar"):
		var box := theme_res.get_stylebox("panel", "HealthBar")
		if box is StyleBoxFlat:
			return (box as StyleBoxFlat).bg_color
	return Color(0.08, 0.08, 0.1, 0.92)

func _fill_for_ratio(ratio: float) -> Color:
	var high := _theme_color("fill_high", Color(0.30, 0.82, 0.38, 1))
	var mid := _theme_color("fill_mid", Color(0.92, 0.78, 0.22, 1))
	var low := _theme_color("fill_low", Color(0.86, 0.22, 0.18, 1))
	if ratio >= 0.5:
		return mid.lerp(high, (ratio - 0.5) * 2.0)
	return low.lerp(mid, ratio * 2.0)

func _paint_bar() -> void:
	_ensure_sprite()
	if bar_sprite == null:
		return
	var image := Image.create(TEX_W, TEX_H, false, Image.FORMAT_RGBA8)
	var backing := _backing_color()
	var border := _theme_color("border_color", Color(0.55, 0.45, 0.28, 1))
	image.fill(border)
	for y in range(1, TEX_H - 1):
		for x in range(1, TEX_W - 1):
			image.set_pixel(x, y, backing)
	var ratio := clampf(float(last_hp) / float(last_max_hp), 0.0, 1.0)
	var fill := _fill_for_ratio(ratio)
	var inner_w := TEX_W - 4
	var fill_w := int(round(float(inner_w) * ratio))
	for y in range(2, TEX_H - 2):
		for x in range(2, 2 + fill_w):
			image.set_pixel(x, y, fill)
	if last_temp_hp > 0:
		var temp := _theme_color("temp_color", Color(0.45, 0.72, 0.95, 1))
		var temp_ratio := clampf(float(last_temp_hp) / float(last_max_hp), 0.0, 1.0)
		var temp_w: int = maxi(2, int(round(float(inner_w) * temp_ratio)))
		var start := mini(TEX_W - 3, 2 + fill_w)
		for y in range(2, TEX_H - 2):
			for x in range(start, mini(TEX_W - 2, start + temp_w)):
				image.set_pixel(x, y, temp)
	bar_sprite.texture = ImageTexture.create_from_image(image)
