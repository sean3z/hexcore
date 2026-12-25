extends PanelContainer

@onready var portrait_art: TextureRect = $Box/Portrait/Stack/PortraitArt
@onready var mark: Label = $Box/Portrait/Stack/Mark
@onready var name_label: Label = $Box/NameLabel
@onready var hp_label: Label = $Box/HpLabel

var icons = load("res://ui/icon_map.gd")

func apply(actor: Dictionary, active: bool, _color: Color) -> void:
	var caption := str(actor.get("name", actor.get("id", "?")))
	name_label.text = caption
	name_label.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	name_label.clip_text = false
	hp_label.text = "%s/%s" % [actor.get("hp", 0), actor.get("max_hp", 0)]
	hp_label.clip_text = false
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
	modulate = Color(1.06, 1.02, 0.9) if active else Color(0.82, 0.8, 0.76)
