extends Node3D

const BAR_WIDTH_PX := 72.0
const BAR_HEIGHT_PX := 5.0
const TEX_W := 144
const TEX_H := 10
const OVERLAY_PRIORITY := 16
const NAME_FONT_SIZE := 17
const HP_FONT_SIZE := 13
const NAME_OUTLINE := 4
const HP_OUTLINE := 3

var caption: Label3D
var hp_text: Label3D
var status_text: Label3D
var hp_bar: MeshInstance3D
var hp_fill: MeshInstance3D
var bar_sprite: Sprite3D
var theme_res: Theme
var plate_font: Font
var last_hp := 1
var last_max_hp := 1
var last_temp_hp := 0
var footprint := 1.0
var styled := false
var painted_key := ""
var placed_height := -1.0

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
	if status_text == null:
		status_text = get_node_or_null("StatusText")
	if hp_bar == null:
		hp_bar = get_node_or_null("HpBar")
	if hp_fill == null:
		hp_fill = get_node_or_null("HpFill")
	if bar_sprite == null:
		bar_sprite = get_node_or_null("HpBillboard")

func _ensure_theme() -> void:
	if theme_res != null and plate_font != null:
		return
	theme_res = load("res://ui/theme_select.gd").load_active_theme()
	plate_font = _crisp_font()

func _crisp_font() -> Font:
	var base: Font = null
	if theme_res != null and theme_res.has_font("font", "Nameplate"):
		base = theme_res.get_font("font", "Nameplate")
	if base == null and ResourceLoader.exists("res://ui/fonts/SourceSans3-Variable.ttf"):
		base = load("res://ui/fonts/SourceSans3-Variable.ttf")
	if base is FontFile:
		var font := (base as FontFile).duplicate() as FontFile
		font.multichannel_signed_distance_field = true
		font.msdf_pixel_range = 16
		font.msdf_size = 64
		return font
	return base

func _style_label(label: Label3D, font_size: int, outline: int) -> void:
	if label == null:
		return
	label.billboard = BaseMaterial3D.BILLBOARD_ENABLED
	label.shaded = false
	label.double_sided = true
	label.no_depth_test = true
	label.fixed_size = true
	label.render_priority = OVERLAY_PRIORITY + 1
	label.sorting_offset = 8.0
	label.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	label.vertical_alignment = VERTICAL_ALIGNMENT_CENTER
	label.autowrap_mode = TextServer.AUTOWRAP_OFF
	label.width = 2048.0
	label.pixel_size = 0.001
	label.font_size = font_size
	label.outline_size = outline
	if plate_font != null:
		label.font = plate_font
	label.modulate = _theme_label_color("font_color", Color(0.98, 0.97, 0.93, 1))
	label.outline_modulate = _theme_label_color("font_outline_color", Color(0.02, 0.02, 0.03, 1))

func _draw_on_top() -> void:
	if styled:
		return
	_bind()
	_ensure_sprite()
	_ensure_hp_text()
	_style_label(caption, _theme_font_size("Nameplate", NAME_FONT_SIZE), _theme_outline("Nameplate", NAME_OUTLINE))
	_style_label(hp_text, _theme_font_size("NameplateHp", HP_FONT_SIZE), _theme_outline("NameplateHp", HP_OUTLINE))
	_ensure_status_text()
	_style_label(status_text, _theme_font_size("NameplateHp", HP_FONT_SIZE), _theme_outline("NameplateHp", HP_OUTLINE))
	if bar_sprite != null:
		bar_sprite.billboard = BaseMaterial3D.BILLBOARD_ENABLED
		bar_sprite.shaded = false
		bar_sprite.double_sided = true
		bar_sprite.no_depth_test = true
		bar_sprite.fixed_size = true
		bar_sprite.render_priority = OVERLAY_PRIORITY
		bar_sprite.sorting_offset = 8.0
		bar_sprite.centered = true
	styled = true

func draws_on_top() -> bool:
	_bind()
	_ensure_sprite()
	_draw_on_top()
	if caption == null or not caption.no_depth_test:
		return false
	if hp_text == null or not hp_text.no_depth_test:
		return false
	if status_text != null and status_text.visible and not status_text.no_depth_test:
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

func _ensure_status_text() -> void:
	_bind()
	if status_text == null:
		status_text = Label3D.new()
		status_text.name = "StatusText"
		status_text.visible = false
		add_child(status_text)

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
	bar_sprite.fixed_size = true
	bar_sprite.render_priority = OVERLAY_PRIORITY
	bar_sprite.sorting_offset = 8.0
	bar_sprite.pixel_size = 0.001
	bar_sprite.centered = true

func _theme_label_color(name: String, fallback: Color) -> Color:
	_ensure_theme()
	if theme_res != null and theme_res.has_color(name, "Nameplate"):
		return theme_res.get_color(name, "Nameplate")
	return fallback

func _theme_font_size(variation: String, fallback: int) -> int:
	_ensure_theme()
	if theme_res != null and theme_res.has_font_size("font_size", variation):
		return theme_res.get_font_size("font_size", variation)
	return fallback

func _theme_outline(variation: String, fallback: int) -> int:
	_ensure_theme()
	if theme_res != null and theme_res.has_constant("outline_size", variation):
		return theme_res.get_constant("outline_size", variation)
	return fallback

func _apply_theme_caption() -> void:
	_bind()
	_ensure_theme()
	_draw_on_top()

func apply_caption(text: String) -> void:
	_bind()
	if not styled:
		_apply_theme_caption()
	if caption != null and caption.text != text:
		caption.text = text

func apply_status(text: String) -> void:
	_bind()
	_ensure_status_text()
	if not styled:
		_draw_on_top()
	if status_text == null:
		return
	if status_text.text != text:
		status_text.text = text
	status_text.visible = text != ""

func apply_hp(ratio: float) -> void:
	apply_vitals(int(round(ratio * 100.0)), 100, 0)

func apply_vitals(hp: int, max_hp: int, temp_hp: int = 0) -> void:
	_bind()
	if not styled:
		_ensure_theme()
		_ensure_sprite()
		_draw_on_top()
	var next_max := maxi(1, max_hp)
	var next_temp := maxi(0, temp_hp)
	if hp == last_hp and next_max == last_max_hp and next_temp == last_temp_hp and painted_key != "":
		return
	last_hp = hp
	last_max_hp = next_max
	last_temp_hp = next_temp
	_ensure_hp_text()
	if hp_text != null:
		hp_text.text = "%d/%d" % [last_hp, last_max_hp]
	_paint_bar()

func set_footprint(width: float) -> void:
	var next := clampf(width, 0.7, 1.6)
	if is_equal_approx(next, footprint) and painted_key != "":
		return
	footprint = next
	_ensure_sprite()
	_paint_bar()

func place(height: float) -> void:
	_bind()
	if not styled:
		_ensure_sprite()
		_draw_on_top()
	if is_equal_approx(height, placed_height):
		return
	placed_height = height
	if caption != null:
		caption.position = Vector3(0.0, height + 0.42, 0.0)
	if bar_sprite != null:
		bar_sprite.position = Vector3(0.0, height + 0.18, 0.0)
	_ensure_hp_text()
	if hp_text != null:
		hp_text.position = Vector3(0.0, height + 0.02, 0.0)
	_ensure_status_text()
	if status_text != null:
		status_text.position = Vector3(0.0, height - 0.16, 0.0)
	if hp_bar != null:
		hp_bar.visible = false
	if hp_fill != null:
		hp_fill.visible = false

func apply_colors(label_color: Color, _bar_color: Color, _fill_color: Color) -> void:
	_bind()
	_apply_theme_caption()
	if caption != null and (theme_res == null or not theme_res.has_color("font_color", "Nameplate")):
		caption.modulate = label_color
		if hp_text != null:
			hp_text.modulate = label_color
		if status_text != null:
			status_text.modulate = label_color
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
	_ensure_status_text()
	if status_text != null and not shown:
		status_text.visible = false
	set_bar_visible(shown)

func set_vitals_visible(shown: bool) -> void:
	_bind()
	_ensure_hp_text()
	_ensure_sprite()
	if hp_text != null:
		hp_text.visible = shown
	set_bar_visible(shown)
	if hp_bar != null:
		hp_bar.visible = false
	if hp_fill != null:
		hp_fill.visible = false

func set_name_visible(shown: bool) -> void:
	_bind()
	if caption != null:
		caption.visible = shown
	if not shown:
		visible = caption != null and caption.visible or (hp_text != null and hp_text.visible) or (bar_sprite != null and bar_sprite.visible)
	else:
		visible = true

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
	var key := "%d/%d/%d/%.2f" % [last_hp, last_max_hp, last_temp_hp, footprint]
	if key == painted_key and bar_sprite.texture != null:
		return
	painted_key = key
	bar_sprite.texture = ImageTexture.create_from_image(image)
	bar_sprite.scale = Vector3.ONE
	bar_sprite.pixel_size = (BAR_HEIGHT_PX / float(TEX_H)) * 0.0012
