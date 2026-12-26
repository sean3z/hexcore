extends PanelContainer

@onready var portrait_art: TextureRect = $Box/Portrait/Stack/PortraitArt
@onready var mark: Label = $Box/Portrait/Stack/Mark
@onready var name_label: Label = $Box/NameLabel
@onready var hp_label: Label = $Box/HpLabel
@onready var hp_bar: ProgressBar = $Box/HpBar

var icons = load("res://ui/icon_map.gd")

func apply(actor: Dictionary, active: bool, _color: Color) -> void:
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
