extends PanelContainer

signal response_chosen(response_id: String)
signal closed

@onready var speaker_label: Label = %SpeakerLabel
@onready var portrait_rect: TextureRect = %Portrait
@onready var letter_tile: Label = %LetterTile
@onready var body_label: Label = %BodyLabel
@onready var check_label: Label = %CheckLabel
@onready var response_list: VBoxContainer = %ResponseList
@onready var hint_label: Label = %HintLabel
@onready var close_button: Button = %CloseButton

var can_choose := true

func _ready() -> void:
	mouse_filter = Control.MOUSE_FILTER_STOP
	close_button.pressed.connect(func(): closed.emit())
	_place_above_actions()
	var viewport := get_viewport()
	if viewport != null and not viewport.size_changed.is_connected(_place_above_actions):
		viewport.size_changed.connect(_place_above_actions)

func _place_above_actions() -> void:
	var view := get_viewport_rect().size
	var width := minf(920.0, maxf(view.x - 48.0, 320.0))
	var height := minf(392.0, maxf(view.y - 200.0, 240.0))
	set_anchors_preset(Control.PRESET_CENTER_BOTTOM)
	anchor_left = 0.5
	anchor_right = 0.5
	anchor_top = 1.0
	anchor_bottom = 1.0
	offset_left = -width * 0.5
	offset_right = width * 0.5
	offset_bottom = -168.0 if view.y >= 820.0 else -148.0
	offset_top = offset_bottom - height
	custom_minimum_size = Vector2(minf(width, 480.0), minf(height, 240.0))
	if body_label != null:
		body_label.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
		body_label.clip_text = false
	if speaker_label != null:
		speaker_label.clip_text = false

func show_dialogue(dialogue: Dictionary, local_player_id: String) -> void:
	var was_visible := visible
	visible = bool(dialogue.get("active", false))
	if not visible:
		return
	if not was_visible:
		modulate.a = 0.0
		var tween := create_tween()
		tween.tween_property(self, "modulate:a", 1.0, 0.16)
	speaker_label.text = str(dialogue.get("speaker", dialogue.get("npc_name", "NPC")))
	_apply_portrait(dialogue)
	body_label.text = str(dialogue.get("text", ""))
	var last_check := str(dialogue.get("last_check", ""))
	check_label.text = last_check
	check_label.visible = last_check != ""
	var initiator := str(dialogue.get("initiator_player_id", ""))
	can_choose = initiator == "" or initiator == local_player_id or bool(dialogue.get("can_choose", true))
	hint_label.text = tr("Choose a response.") if can_choose else "Watching. Only the initiating player chooses."
	for child in response_list.get_children():
		child.queue_free()
	for response in dialogue.get("responses", []):
		var button := Button.new()
		var label := str(response.get("text", ""))
		if bool(response.get("has_check", false)):
			label = "%s  [%s DC %s]" % [label, str(response.get("skill", "check")).capitalize(), str(response.get("dc", 0))]
		button.text = label
		button.theme_type_variation = &"ChoiceButton"
		button.alignment = HORIZONTAL_ALIGNMENT_LEFT
		button.disabled = not can_choose
		var response_id := str(response.get("id", ""))
		button.pressed.connect(func(): response_chosen.emit(response_id))
		response_list.add_child(button)
	close_button.disabled = not can_choose

func _apply_portrait(dialogue: Dictionary) -> void:
	var path := str(dialogue.get("portrait", ""))
	var texture: Texture2D = null
	if path != "":
		var resolved := path
		if not resolved.begins_with("res://") and not resolved.begins_with("user://"):
			resolved = "res://" + resolved.trim_prefix("/")
		if ResourceLoader.exists(resolved):
			texture = load(resolved)
		elif FileAccess.file_exists(resolved):
			var image := Image.new()
			if image.load(resolved) == OK:
				texture = ImageTexture.create_from_image(image)
		elif FileAccess.file_exists(ProjectSettings.globalize_path(resolved)):
			var image := Image.new()
			if image.load(ProjectSettings.globalize_path(resolved)) == OK:
				texture = ImageTexture.create_from_image(image)
	if texture != null:
		portrait_rect.texture = texture
		portrait_rect.visible = true
		letter_tile.visible = false
	else:
		portrait_rect.texture = null
		portrait_rect.visible = false
		letter_tile.visible = true
		var caption := str(dialogue.get("speaker", dialogue.get("npc_name", "?")))
		letter_tile.text = caption.substr(0, 1).to_upper()
