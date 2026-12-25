extends VBoxContainer

signal member_pressed(actor_id: String)

func set_party(actors: Array, leader_id: String) -> void:
	for child in get_children():
		remove_child(child)
		child.queue_free()
	for actor in actors:
		if str(actor.get("side", "")) != "party":
			continue
		var card := PanelContainer.new()
		card.theme_type_variation = &"PortraitFrame"
		card.custom_minimum_size = Vector2(92, 108)
		var box := VBoxContainer.new()
		card.add_child(box)
		var stack := Control.new()
		stack.custom_minimum_size = Vector2(72, 72)
		var portrait := TextureRect.new()
		portrait.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
		portrait.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
		portrait.stretch_mode = TextureRect.STRETCH_KEEP_ASPECT_COVERED
		var path := str(actor.get("portrait", ""))
		if path != "" and ResourceLoader.exists(path):
			portrait.texture = load(path)
		stack.add_child(portrait)
		var ring := TextureRect.new()
		ring.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
		ring.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
		ring.stretch_mode = TextureRect.STRETCH_KEEP_ASPECT_CENTERED
		if ResourceLoader.exists("res://assets/ui/portrait_ring.png"):
			ring.texture = load("res://assets/ui/portrait_ring.png")
		ring.mouse_filter = Control.MOUSE_FILTER_IGNORE
		stack.add_child(ring)
		box.add_child(stack)
		var hp := ProgressBar.new()
		hp.max_value = max(1, int(actor.get("max_hp", 1)))
		hp.value = int(actor.get("hp", 0))
		hp.show_percentage = false
		hp.custom_minimum_size = Vector2(72, 10)
		box.add_child(hp)
		var name_label := Label.new()
		name_label.text = str(actor.get("name", actor.get("id", "")))
		name_label.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
		box.add_child(name_label)
		if str(actor.get("id", "")) == leader_id:
			card.modulate = Color(1.08, 1.04, 0.92)
		var captured := str(actor.get("id", ""))
		card.gui_input.connect(func(event: InputEvent):
			if event is InputEventMouseButton and event.pressed and event.button_index == MOUSE_BUTTON_LEFT:
				member_pressed.emit(captured)
		)
		add_child(card)
