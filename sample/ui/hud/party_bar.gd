extends VBoxContainer

signal member_pressed(actor_id: String)

var icons = load("res://ui/icon_map.gd")
var last_actors: Array = []
var last_leader := ""
var compact := false
var card_width := 108.0

func _ready() -> void:
	var viewport := get_viewport()
	if viewport != null and not viewport.size_changed.is_connected(_on_viewport_resized):
		viewport.size_changed.connect(_on_viewport_resized)

func _on_viewport_resized() -> void:
	if not last_actors.is_empty():
		_rebuild()

func set_party(actors: Array, leader_id: String) -> void:
	last_actors = actors.duplicate(true)
	last_leader = leader_id
	_rebuild()

func fit_available(width: float, height: float, short: bool) -> void:
	card_width = width
	var members := 0
	for actor in last_actors:
		if str(actor.get("side", "")) == "party":
			members += 1
	compact = short or (members > 0 and height < float(members) * 168.0)
	if not last_actors.is_empty():
		_rebuild()

func _rebuild() -> void:
	for child in get_children():
		remove_child(child)
		child.queue_free()
	for actor in last_actors:
		if str(actor.get("side", "")) != "party":
			continue
		var card := PanelContainer.new()
		card.theme_type_variation = &"PortraitFrame"
		card.custom_minimum_size = Vector2(card_width, 112.0 if compact else 164.0)
		var box := VBoxContainer.new()
		card.add_child(box)
		var crest := TextureRect.new()
		var crest_size := 52.0 if compact else 72.0
		crest.custom_minimum_size = Vector2(crest_size, crest_size)
		crest.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
		crest.stretch_mode = TextureRect.STRETCH_KEEP_ASPECT_CENTERED
		var crest_tex: Texture2D = icons.crest_for(actor)
		crest.texture = crest_tex
		box.add_child(crest)
		var hp_value := int(actor.get("hp", 0))
		var hp_max: int = maxi(1, int(actor.get("max_hp", 1)))
		var hp := ProgressBar.new()
		hp.max_value = hp_max
		hp.value = clampi(hp_value, 0, hp_max)
		hp.show_percentage = false
		hp.custom_minimum_size = Vector2(maxf(card_width - 24.0, 64.0), 12)
		box.add_child(hp)
		var hp_label := Label.new()
		hp_label.theme_type_variation = &"NameplateHp"
		hp_label.text = "%d/%d" % [hp_value, hp_max]
		hp_label.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
		hp_label.clip_text = false
		box.add_child(hp_label)
		if not compact:
			var name_label := Label.new()
			name_label.text = str(actor.get("name", actor.get("id", "")))
			name_label.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
			name_label.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
			name_label.clip_text = false
			box.add_child(name_label)
		if str(actor.get("id", "")) == last_leader:
			card.modulate = Color(1.08, 1.04, 0.92)
		var captured := str(actor.get("id", ""))
		card.gui_input.connect(func(event: InputEvent):
			if event is InputEventMouseButton and event.pressed and event.button_index == MOUSE_BUTTON_LEFT:
				member_pressed.emit(captured)
		)
		add_child(card)
