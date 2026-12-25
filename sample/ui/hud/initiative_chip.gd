extends PanelContainer

@onready var swatch: ColorRect = %Swatch
@onready var badge: ColorRect = %Badge
@onready var mark: Label = %Mark
@onready var portrait_art: TextureRect = %PortraitArt
@onready var name_label: Label = %NameLabel
@onready var hp_label: Label = %HpLabel

func apply(actor: Dictionary, active: bool, color: Color) -> void:
	var shown := color.lightened(0.18) if active else color
	swatch.color = shown.darkened(0.35)
	badge.color = shown
	var caption := str(actor.get("name", actor.get("id", "?")))
	mark.text = caption.substr(0, 1).to_upper()
	_apply_portrait(str(actor.get("portrait", "")), caption)
	name_label.text = caption
	hp_label.text = "%s/%s" % [actor.get("hp", 0), actor.get("max_hp", 0)]
	modulate = Color(1.08, 1.02, 0.88) if active else Color(0.86, 0.84, 0.8)

func _apply_portrait(path: String, caption: String) -> void:
	var texture: Texture2D = null
	if path != "":
		var resolved := path
		if not resolved.begins_with("res://"):
			resolved = "res://" + resolved.trim_prefix("/")
		if ResourceLoader.exists(resolved):
			texture = load(resolved)
	if texture != null:
		portrait_art.texture = texture
		portrait_art.visible = true
		mark.visible = false
	else:
		portrait_art.texture = null
		portrait_art.visible = false
		mark.visible = true
		mark.text = caption.substr(0, 1).to_upper()
