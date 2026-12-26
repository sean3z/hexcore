extends PanelContainer

@onready var portrait_art: TextureRect = $Box/Portrait/Stack/PortraitArt
@onready var mark: Label = $Box/Portrait/Stack/Mark
@onready var name_label: Label = $Box/NameLabel
@onready var hp_label: Label = $Box/HpLabel
@onready var hp_bar: ProgressBar = $Box/HpBar

var icons = load("res://ui/icon_map.gd")
var actor_id := ""
var badge: PanelContainer
var badge_label: Label
var badge_tween: Tween
var badge_total := -999

func apply(actor: Dictionary, active: bool, _color: Color) -> void:
	actor_id = str(actor.get("id", ""))
	var caption := str(actor.get("name", actor.get("id", "?")))
	name_label.text = caption
	name_label.visible = active
	name_label.theme_type_variation = &"ModeLabel"
	name_label.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	name_label.clip_text = false
	name_label.autowrap_mode = TextServer.AUTOWRAP_OFF
	tooltip_text = caption
	mouse_filter = Control.MOUSE_FILTER_STOP
	var hp := int(actor.get("hp", 0))
	var hp_max: int = maxi(1, int(actor.get("max_hp", 1)))
	hp_label.text = "%s/%s" % [hp, hp_max]
	hp_bar.max_value = hp_max
	hp_bar.value = clampi(hp, 0, hp_max)
	var crest: Texture2D = icons.crest_for(actor)
	if crest != null:
		portrait_art.texture = crest
		portrait_art.visible = true
		mark.visible = false
	else:
		portrait_art.texture = null
		portrait_art.visible = false
		mark.visible = true
		mark.text = caption.substr(0, 1).to_upper()
	theme_type_variation = &"InitiativeChipActive" if active else &"InitiativeChip"
	modulate = Color(1, 1, 1, 1) if active else Color(0.86, 0.84, 0.80, 1)
	if active:
		custom_minimum_size.x = maxf(custom_minimum_size.x, caption_width())
	clip_contents = false

func show_initiative(total: int, hold: float) -> void:
	_ensure_badge()
	if badge_total == total and badge.visible and badge_tween != null and badge_tween.is_valid():
		return
	badge_total = total
	badge_label.text = str(total)
	badge.visible = true
	badge.modulate.a = 1.0
	if badge_tween != null and badge_tween.is_valid():
		badge_tween.kill()
	badge_tween = create_tween()
	badge_tween.tween_interval(hold)
	badge_tween.tween_property(badge, "modulate:a", 0.0, 0.7)
	badge_tween.tween_callback(func() -> void: badge.visible = false)

func _ensure_badge() -> void:
	if badge != null:
		return
	var overlay := Control.new()
	overlay.mouse_filter = Control.MOUSE_FILTER_IGNORE
	overlay.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	add_child(overlay)
	badge = PanelContainer.new()
	badge.theme_type_variation = &"InitiativeBadge"
	badge.mouse_filter = Control.MOUSE_FILTER_IGNORE
	badge.set_anchors_preset(Control.PRESET_CENTER_TOP)
	badge.grow_horizontal = Control.GROW_DIRECTION_BOTH
	badge.grow_vertical = Control.GROW_DIRECTION_END
	badge.offset_left = -16.0
	badge.offset_top = -8.0
	badge.offset_right = 16.0
	badge.offset_bottom = 14.0
	badge.custom_minimum_size = Vector2(32, 22)
	badge_label = Label.new()
	badge_label.theme_type_variation = &"InitiativeBadgeLabel"
	badge_label.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	badge_label.vertical_alignment = VERTICAL_ALIGNMENT_CENTER
	badge_label.mouse_filter = Control.MOUSE_FILTER_IGNORE
	badge.add_child(badge_label)
	overlay.add_child(badge)
	badge.visible = false

func caption_width() -> float:
	if name_label == null:
		return custom_minimum_size.x
	var font := name_label.get_theme_font(&"font")
	var font_size := name_label.get_theme_font_size(&"font_size")
	var text_w := 0.0
	if font != null:
		text_w = font.get_string_size(name_label.text, HORIZONTAL_ALIGNMENT_LEFT, -1, font_size).x
	var pad := 0.0
	var panel := get_theme_stylebox(&"panel")
	if panel != null:
		pad = panel.get_margin(SIDE_LEFT) + panel.get_margin(SIDE_RIGHT)
	var gap := float(get_theme_constant(&"separation", &"HBoxContainer"))
	return ceilf(text_w + pad + gap * 2.0)
