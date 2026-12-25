extends Control

@export var layout_config := "res://ui/hud_layout.yaml"

var slots: Dictionary = {}
var palette: Dictionary = {}
var floater_scene: PackedScene
var nameplate_scene: PackedScene

func _ready() -> void:
	set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	_fit_to_viewport()
	_load_layout()
	var viewport := get_viewport()
	if viewport != null and not viewport.size_changed.is_connected(_fit_to_viewport):
		viewport.size_changed.connect(_fit_to_viewport)

func _fit_to_viewport() -> void:
	var viewport := get_viewport()
	if viewport == null:
		return
	set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	position = Vector2.ZERO

func slot(id: String) -> Node:
	return slots.get(id)

func _load_layout() -> void:
	var yaml := load("res://ui/yaml_config.gd")
	var layout: Dictionary = yaml.load_map(layout_config)
	var theme_select := load("res://ui/theme_select.gd")
	theme = theme_select.load_active_theme()
	if theme == null:
		var theme_path := str(layout.get("theme", "res://ui/hexcore_theme.tres"))
		if ResourceLoader.exists(theme_path):
			theme = load(theme_path)
	var palette_path := str(layout.get("palette", "res://ui/hud_palette.yaml"))
	var cfg := ConfigFile.new()
	if cfg.load("user://hexcore_settings.cfg") == OK and bool(cfg.get_value("settings", "colorblind", false)):
		palette_path = "res://ui/hud_palette_colorblind.yaml"
	palette = yaml.load_map(palette_path)
	for entry in yaml.load_slots(layout_config):
		var id := str(entry.get("id", ""))
		var scene_path := str(entry.get("scene", ""))
		if id == "" or scene_path == "" or not ResourceLoader.exists(scene_path):
			continue
		var packed: PackedScene = load(scene_path)
		if id == "floater":
			floater_scene = packed
			continue
		if id == "nameplate":
			nameplate_scene = packed
			continue
		var node: Node = packed.instantiate()
		node.name = id
		add_child(node)
		slots[id] = node
