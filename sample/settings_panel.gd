extends PanelContainer

signal closed

const ACTIONS := ["pause", "character_sheet", "controls", "inventory", "end_turn"]
const ACTION_LABELS := {
	"pause": "Pause",
	"character_sheet": "Character Sheet",
	"controls": "Controls",
	"inventory": "Inventory",
	"end_turn": "End Turn",
}
const DEFAULT_KEYS := {
	"pause": KEY_ESCAPE,
	"character_sheet": KEY_C,
	"controls": KEY_F1,
	"inventory": KEY_I,
	"end_turn": KEY_SPACE,
}

var waiting_action := ""
var rebind_buttons: Dictionary = {}

func _ready() -> void:
	theme = load("res://ui/theme_select.gd").load_active_theme()
	theme_type_variation = &"OpaquePanel"
	set_anchors_preset(Control.PRESET_CENTER)
	offset_left = -320
	offset_top = -340
	offset_right = 320
	offset_bottom = 370
	z_index = 20
	var box := VBoxContainer.new()
	add_child(box)
	var title := Label.new()
	title.text = tr("Settings")
	title.theme_type_variation = &"TitleLabel"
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
	_add_roll_popup_row(box)
	for action in ACTIONS:
		var button := Button.new()
		button.text = _rebind_label(action)
		button.pressed.connect(_begin_rebind.bind(action, button))
		rebind_buttons[action] = button
		box.add_child(button)
	var close := Button.new()
	close.text = tr("Close")
	close.pressed.connect(func(): closed.emit())
	box.add_child(close)
	_load()

func _labeled_row(box: VBoxContainer, caption: String, control: Control) -> void:
	var row := HBoxContainer.new()
	var label := Label.new()
	label.text = tr(caption)
	label.custom_minimum_size = Vector2(140, 0)
	row.add_child(label)
	control.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	row.add_child(control)
	box.add_child(row)

func _add_window_row(box: VBoxContainer) -> void:
	var row := OptionButton.new()
	row.name = "WindowMode"
	row.add_item(tr("Windowed"))
	row.add_item(tr("Fullscreen"))
	row.add_item(tr("1280x720"))
	row.add_item(tr("1920x1080"))
	row.item_selected.connect(_apply_window)
	_labeled_row(box, "Window mode", row)

func _add_scale_row(box: VBoxContainer) -> void:
	var slider := HSlider.new()
	slider.name = "TextScale"
	slider.min_value = 0.8
	slider.max_value = 1.6
	slider.step = 0.1
	slider.value = 1.0
	slider.value_changed.connect(_apply_scale)
	_labeled_row(box, "UI scale", slider)

func _add_quality_row(box: VBoxContainer) -> void:
	var row := OptionButton.new()
	row.name = "Quality"
	row.add_item(tr("Low"))
	row.add_item(tr("Medium"))
	row.add_item(tr("High"))
	row.item_selected.connect(_apply_quality)
	_labeled_row(box, "Quality", row)

func _add_volume_row(box: VBoxContainer, bus: String) -> void:
	var slider := HSlider.new()
	slider.name = "Vol" + bus
	slider.min_value = 0
	slider.max_value = 1
	slider.step = 0.05
	slider.value = 0.8
	slider.value_changed.connect(func(value: float): _apply_volume(bus, value))
	_labeled_row(box, bus, slider)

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

func _add_roll_popup_row(box: VBoxContainer) -> void:
	var toggle := CheckButton.new()
	toggle.name = "RollPopups"
	toggle.text = tr("Show roll popups")
	toggle.button_pressed = true
	toggle.toggled.connect(func(on: bool): _save_flag("roll_popups", on))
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
		theme_res.default_font_size = int(round(24.0 * value))
	var viewport := get_viewport()
	if viewport != null:
		viewport.size_changed.emit()
	_save_flag("text_scale", value)

func _apply_quality(index: int) -> void:
	var viewport := get_viewport()
	viewport.msaa_3d = Viewport.MSAA_DISABLED if index == 0 else Viewport.MSAA_2X
	_save_flag("quality", index)
	var main := get_tree().current_scene
	if main != null and main.get("graphics") != null and main.graphics.has_method("setup"):
		main.graphics.setup(main)
		if main.get("world_env") != null and main.world_env != null and main.graphics.has_method("apply_environment"):
			main.graphics.apply_environment(main.world_env.environment)

func _apply_volume(bus: String, value: float) -> void:
	var index := AudioServer.get_bus_index(bus)
	if index >= 0:
		AudioServer.set_bus_volume_db(index, linear_to_db(maxf(value, 0.0001)))
	_save_flag("vol_" + bus, value)

func _apply_palette(on: bool) -> void:
	_save_flag("colorblind", on)
	if on:
		RenderingServer.set_default_clear_color(Color(0.08, 0.09, 0.12))
	var main := get_tree().current_scene
	if main != null and main.has_method("reload_palette"):
		main.reload_palette()

func _action_key_name(action: String) -> String:
	if InputMap.has_action(action):
		for event in InputMap.action_get_events(action):
			if event is InputEventKey:
				return OS.get_keycode_string(event.physical_keycode)
	if DEFAULT_KEYS.has(action):
		return OS.get_keycode_string(int(DEFAULT_KEYS[action]))
	return "?"

func _rebind_label(action: String) -> String:
	return "%s: %s" % [tr(str(ACTION_LABELS.get(action, action))), _action_key_name(action)]

func _begin_rebind(action: String, button: Button) -> void:
	waiting_action = action
	button.text = tr("Press a key for %s") % tr(str(ACTION_LABELS.get(action, action)))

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
	if rebind_buttons.has(waiting_action):
		rebind_buttons[waiting_action].text = _rebind_label(waiting_action)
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
		for action in ACTIONS:
			if rebind_buttons.has(action):
				rebind_buttons[action].text = _rebind_label(action)
		return
	for action in ACTIONS:
		if cfg.has_section_key("keys", action):
			var key := InputEventKey.new()
			key.physical_keycode = int(cfg.get_value("keys", action))
			if not InputMap.has_action(action):
				InputMap.add_action(action)
			InputMap.action_erase_events(action)
			InputMap.action_add_event(action, key)
		if rebind_buttons.has(action):
			rebind_buttons[action].text = _rebind_label(action)
	if cfg.has_section_key("settings", "text_scale"):
		_apply_scale(float(cfg.get_value("settings", "text_scale")))
	if cfg.has_section_key("settings", "window"):
		_apply_window(int(cfg.get_value("settings", "window")))
	if cfg.has_section_key("settings", "quality"):
		_apply_quality(int(cfg.get_value("settings", "quality")))
	for bus in ["Master", "SFX", "Ambience", "Music", "UI"]:
		if cfg.has_section_key("settings", "vol_" + bus):
			_apply_volume(bus, float(cfg.get_value("settings", "vol_" + bus)))
	if cfg.has_section_key("settings", "colorblind"):
		_apply_palette(bool(cfg.get_value("settings", "colorblind")))
	var roll_toggle := find_child("RollPopups", true, false) as CheckButton
	if roll_toggle != null:
		roll_toggle.button_pressed = bool(cfg.get_value("settings", "roll_popups", true))
	var caption_toggle := find_child("Captions", true, false) as CheckButton
	if caption_toggle != null and cfg.has_section_key("settings", "captions"):
		caption_toggle.button_pressed = bool(cfg.get_value("settings", "captions", false))
