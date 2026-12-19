extends PanelContainer

@onready var swatch: ColorRect = %Swatch
@onready var badge: ColorRect = %Badge
@onready var mark: Label = %Mark
@onready var name_label: Label = %NameLabel
@onready var hp_label: Label = %HpLabel

func apply(actor: Dictionary, active: bool, color: Color) -> void:
	var shown := color.lightened(0.18) if active else color
	swatch.color = shown.darkened(0.35)
	badge.color = shown
	var caption := str(actor.get("name", actor.get("id", "?")))
	mark.text = caption.substr(0, 1).to_upper()
	name_label.text = caption
	hp_label.text = "%s/%s" % [actor.get("hp", 0), actor.get("max_hp", 0)]
