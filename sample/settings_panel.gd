extends PanelContainer

signal closed

const ACTIONS := ["pause", "character_sheet", "controls", "inventory", "end_turn"]

var waiting_action := ""

func _ready() -> void:
	theme = load("res://ui/theme_select.gd").load_active_theme()
	set_anchors_preset(Control.PRESET_CENTER)
	offset_left = -300
	offset_top = -320
	offset_right = 300
	offset_bottom = 320
	z_index = 20
	var box := VBoxContainer.new()
	add_child(box)
	var title := Label.new()
	title.text = tr("Settings")
	box.add_child(title)
	_add_window_row(box)
	_add_scale_row(box)
	_add_quality_row(box)
	_add_volume_row(box, "Master")
	_add_volume_row(box, "SFX")
	_add_volume_row(box, "Ambience")
	_add_volume_row(box, "Music")
	_add_volume_row(box, "UI")
	_add_palette_row(box)
	_add_caption_row(box)
	for action in ACTIONS:
		var button := Button.new()
		button.text = tr("Rebind %s") % action
		button.pressed.connect(_begin_rebind.bind(action, button))
		box.add_child(button)
	var close := Button.new()
	close.text = tr("Close")
	close.pressed.connect(func(): closed.emit())
	box.add_child(close)
	_load()

func _add_window_row(box: VBoxContainer) -> void:
	var row := OptionButton.new()
	row.name = "WindowMode"
	row.add_item(tr("Windowed"))
	row.add_item(tr("Fullscreen"))
	row.add_item(tr("1280x720"))
	row.add_item(tr("1920x1080"))
	row.item_selected.connect(_apply_window)
	box.add_child(row)

func _add_scale_row(box: VBoxContainer) -> void:
	var slider := HSlider.new()
	slider.name = "TextScale"
	slider.min_value = 0.8
	slider.max_value = 1.6
	slider.step = 0.1
	slider.value = 1.0
	slider.value_changed.connect(_apply_scale)
	box.add_child(slider)

func _add_quality_row(box: VBoxContainer) -> void:
	var row := OptionButton.new()
	row.name = "Quality"
	row.add_item(tr("Low"))
	row.add_item(tr("Medium"))
	row.add_item(tr("High"))
	row.item_selected.connect(_apply_quality)
	box.add_child(row)

func _add_volume_row(box: VBoxContainer, bus: String) -> void:
	var slider := HSlider.new()
	slider.name = "Vol" + bus
	slider.min_value = 0
	slider.max_value = 1
	slider.step = 0.05
	slider.value = 0.8
	slider.value_changed.connect(func(value: float): _apply_volume(bus, value))
	box.add_child(slider)

func _add_palette_row(box: VBoxContainer) -> void:
	var toggle := CheckButton.new()
	toggle.name = "Colorblind"
	toggle.text = tr("Colorblind-safe palette")
	toggle.toggled.connect(_apply_palette)
	box.add_child(toggle)

func _add_caption_row(box: VBoxContainer) -> void:
	var toggle := CheckButton.new()
	toggle.name = "Captions"
	toggle.text = tr("Captions for audio cues")
	toggle.toggled.connect(func(on: bool): _save_flag("captions", on))
	box.add_child(toggle)

func _apply_window(index: int) -> void:
	if index == 1:
		DisplayServer.window_set_mode(DisplayServer.WINDOW_MODE_FULLSCREEN)
	else:
		DisplayServer.window_set_mode(DisplayServer.WINDOW_MODE_WINDOWED)
		if index == 2:
			DisplayServer.window_set_size(Vector2i(1280, 720))
		elif index == 3:
			DisplayServer.window_set_size(Vector2i(1920, 1080))
	_save_flag("window", index)

func _apply_scale(value: float) -> void:
	get_tree().root.content_scale_factor = value
	var theme_res: Theme = theme
	if theme_res != null:
		theme_res.default_font_size = int(round(16.0 * value))
	_save_flag("text_scale", value)

func _apply_quality(index: int) -> void:
	var viewport := get_viewport()
	viewport.msaa_3d = Viewport.MSAA_DISABLED if index == 0 else Viewport.MSAA_2X
	_save_flag("quality", index)

func _apply_volume(bus: String, value: float) -> void:
	var index := AudioServer.get_bus_index(bus)
	if index >= 0:
		AudioServer.set_bus_volume_db(index, linear_to_db(maxf(value, 0.0001)))
	_save_flag("vol_" + bus, value)

func _apply_palette(on: bool) -> void:
	_save_flag("colorblind", on)
	if on:
		RenderingServer.set_default_clear_color(Color(0.08, 0.09, 0.12))

func _begin_rebind(action: String, button: Button) -> void:
	waiting_action = action
	button.text = tr("Press a key for %s") % action

func _unhandled_input(event: InputEvent) -> void:
	if waiting_action == "" or not (event is InputEventKey) or not event.pressed:
		return
	if not InputMap.has_action(waiting_action):
		InputMap.add_action(waiting_action)
	InputMap.action_erase_events(waiting_action)
	InputMap.action_add_event(waiting_action, event)
	var cfg := ConfigFile.new()
	cfg.load("user://hexcore_settings.cfg")
	cfg.set_value("keys", waiting_action, event.physical_keycode)
	cfg.save("user://hexcore_settings.cfg")
	waiting_action = ""
	get_viewport().set_input_as_handled()

func _save_flag(key: String, value: Variant) -> void:
	var cfg := ConfigFile.new()
	cfg.load("user://hexcore_settings.cfg")
	cfg.set_value("settings", key, value)
	cfg.save("user://hexcore_settings.cfg")

func _load() -> void:
	var cfg := ConfigFile.new()
	if cfg.load("user://hexcore_settings.cfg") != OK:
		return
	for action in ACTIONS:
		if cfg.has_section_key("keys", action):
			var key := InputEventKey.new()
			key.physical_keycode = int(cfg.get_value("keys", action))
			if not InputMap.has_action(action):
				InputMap.add_action(action)
			InputMap.action_erase_events(action)
			InputMap.action_add_event(action, key)
