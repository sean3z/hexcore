extends Control

@export var layout_config := "res://ui/hud_layout.yaml"

const SAFE := 16.0
const HOTBAR_MAX := 1180.0
const LOG_MAX := 360.0
const LOG_MIN := 280.0
const PARTY_WIDE := 80.0
const PARTY_NARROW := 72.0

var slots: Dictionary = {}
var palette: Dictionary = {}
var floater_scene: PackedScene
var nameplate_scene: PackedScene

func _ready() -> void:
	set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	_apply_saved_ui_scale()
	_fit_to_viewport()
	_load_layout()
	_layout_hud()
	var viewport := get_viewport()
	if viewport != null and not viewport.size_changed.is_connected(_on_viewport_resized):
		viewport.size_changed.connect(_on_viewport_resized)

func _on_viewport_resized() -> void:
	_fit_to_viewport()
	_layout_hud()

func _fit_to_viewport() -> void:
	var viewport := get_viewport()
	if viewport == null:
		return
	set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	position = Vector2.ZERO

func _apply_saved_ui_scale() -> void:
	var cfg := ConfigFile.new()
	if cfg.load("user://hexcore_settings.cfg") != OK:
		return
	if not cfg.has_section_key("settings", "text_scale"):
		return
	var value := float(cfg.get_value("settings", "text_scale", 1.0))
	get_tree().root.content_scale_factor = value
	if theme != null:
		theme.default_font_size = int(round(24.0 * value))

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
	_apply_saved_ui_scale()

func _layout_hud() -> void:
	var view := get_viewport_rect().size
	if view.x < 64.0 or view.y < 64.0:
		return
	var narrow := view.x < 1500.0
	var short := view.y < 820.0
	var party_w := PARTY_NARROW if narrow else PARTY_WIDE
	var log_w := clampf(view.x * 0.18, LOG_MIN, LOG_MAX)
	if narrow:
		log_w = clampf(view.x * 0.22, 240.0, 300.0)
	_place_status()
	_place_party(party_w, short)
	_place_initiative()
	_place_hotbar(view, short, log_w)
	_place_log(log_w, short, narrow)
	_place_turn_banner()
	_place_center_panel(slots.get("reaction"), 440.0, 160.0)
	_place_center_panel(slots.get("lobby"), 560.0, 420.0)
	if slots.get("party_select") is Control:
		var select := slots.get("party_select") as Control
		select.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)

func _place_status() -> void:
	var status := slots.get("status") as Control
	if status == null:
		return
	if status.has_method("fit_to_width"):
		status.fit_to_width(220.0)
	var height := maxf(status.get_combined_minimum_size().y, 28.0)
	status.set_anchors_preset(Control.PRESET_TOP_LEFT)
	status.offset_left = SAFE
	status.offset_top = SAFE
	status.offset_right = SAFE + 220.0
	status.offset_bottom = SAFE + height
	status.grow_horizontal = Control.GROW_DIRECTION_END
	status.grow_vertical = Control.GROW_DIRECTION_END

func _place_party(party_w: float, short: bool) -> void:
	var party := slots.get("party_bar") as Control
	if party == null:
		return
	var status := slots.get("status") as Control
	var top := 72.0
	if status != null:
		top = status.offset_bottom + 12.0
	party.set_anchors_preset(Control.PRESET_LEFT_WIDE)
	party.anchor_left = 0.0
	party.anchor_right = 0.0
	party.anchor_top = 0.0
	party.anchor_bottom = 1.0
	party.offset_left = SAFE
	party.offset_top = top
	party.offset_right = SAFE + party_w
	party.offset_bottom = -148.0 if not short else -132.0
	party.grow_horizontal = Control.GROW_DIRECTION_END
	party.grow_vertical = Control.GROW_DIRECTION_BOTH
	if party.has_method("fit_available"):
		var view_h := get_viewport_rect().size.y
		var party_h := maxf(view_h - party.offset_top + party.offset_bottom, 120.0)
		party.fit_available(party_w, party_h, short)

func _place_initiative() -> void:
	var bar := slots.get("initiative") as Control
	if bar == null:
		return
	var view := get_viewport_rect().size
	var width := minf(720.0, view.x - SAFE * 2.0 - 240.0)
	bar.set_anchors_preset(Control.PRESET_CENTER_TOP)
	bar.anchor_left = 0.5
	bar.anchor_right = 0.5
	bar.anchor_top = 0.0
	bar.anchor_bottom = 0.0
	bar.offset_left = -width * 0.5
	bar.offset_right = width * 0.5
	bar.offset_top = SAFE
	bar.offset_bottom = SAFE + 112.0
	bar.grow_horizontal = Control.GROW_DIRECTION_BOTH
	if bar.has_method("fit_available"):
		bar.fit_available(width)

func _place_log(log_w: float, short: bool, narrow: bool) -> void:
	var log_panel := slots.get("log") as Control
	if log_panel == null:
		return
	var expanded := false
	if log_panel.get("collapsed") != null:
		expanded = not bool(log_panel.get("collapsed"))
	var height := 280.0 if expanded else 168.0
	if log_panel.has_method("collapsed_height") and not expanded:
		height = float(log_panel.collapsed_height())
	var view := get_viewport_rect().size
	var hotbar := slots.get("hotbar") as Control
	var bottom := SAFE
	if hotbar != null and hotbar.visible:
		var hotbar_rect := hotbar.get_global_rect()
		var hotbar_h := hotbar_rect.size.y if hotbar_rect.size.y > 1.0 else 128.0
		var log_left := view.x - SAFE - log_w
		if hotbar_rect.end.x > log_left - 8.0:
			bottom = SAFE + hotbar_h + 8.0
	log_panel.set_anchors_preset(Control.PRESET_BOTTOM_RIGHT)
	log_panel.anchor_left = 1.0
	log_panel.anchor_right = 1.0
	log_panel.anchor_top = 1.0
	log_panel.anchor_bottom = 1.0
	log_panel.offset_left = -(SAFE + log_w)
	log_panel.offset_right = -SAFE
	log_panel.offset_bottom = -bottom
	log_panel.offset_top = -(bottom + height)
	log_panel.grow_horizontal = Control.GROW_DIRECTION_BEGIN
	log_panel.grow_vertical = Control.GROW_DIRECTION_BEGIN
	if log_panel.has_method("fit_available"):
		log_panel.fit_available(log_w, short, narrow)

func _place_hotbar(view: Vector2, short: bool, log_w: float) -> void:
	var hotbar := slots.get("hotbar") as Control
	if hotbar == null:
		return
	var log_reserve := log_w + 16.0
	var width := minf(HOTBAR_MAX, view.x - SAFE * 2.0 - log_reserve)
	width = minf(width, view.x - (SAFE + log_w + 8.0) * 2.0)
	var height := hotbar.get_combined_minimum_size().y
	if height < 72.0:
		height = 96.0 if not short else 88.0
	hotbar.clip_contents = false
	hotbar.set_anchors_preset(Control.PRESET_CENTER_BOTTOM)
	hotbar.anchor_left = 0.5
	hotbar.anchor_right = 0.5
	hotbar.anchor_top = 1.0
	hotbar.anchor_bottom = 1.0
	hotbar.offset_left = -width * 0.5
	hotbar.offset_right = width * 0.5
	hotbar.offset_top = -(SAFE + height)
	hotbar.offset_bottom = -SAFE
	hotbar.grow_horizontal = Control.GROW_DIRECTION_BOTH
	hotbar.grow_vertical = Control.GROW_DIRECTION_BEGIN
	hotbar.custom_minimum_size = Vector2(minf(width, 640.0), 0.0)
	if hotbar.has_method("fit_available"):
		hotbar.fit_available(width, short)
	height = maxf(hotbar.get_combined_minimum_size().y, 1.0)
	hotbar.offset_top = -(SAFE + height)

func ribbon_bottom() -> float:
	var bar := slots.get("initiative") as Control
	if bar == null:
		return 104.0
	var rect := bar.get_global_rect()
	if rect.size.y > 1.0:
		return rect.end.y
	return bar.offset_bottom

func _place_turn_banner() -> void:
	var banner := get_node_or_null("TurnBanner") as Control
	if banner == null and get_parent() != null:
		banner = get_parent().get_node_or_null("TurnBanner") as Control
	if banner == null:
		return
	var top := ribbon_bottom() + 12.0
	banner.set_anchors_preset(Control.PRESET_CENTER_TOP)
	banner.anchor_left = 0.5
	banner.anchor_right = 0.5
	banner.anchor_top = 0.0
	banner.anchor_bottom = 0.0
	banner.offset_left = -280.0
	banner.offset_right = 280.0
	banner.offset_top = top
	banner.offset_bottom = top + 42.0

func _place_center_panel(node: Variant, max_w: float, max_h: float) -> void:
	if not (node is Control):
		return
	var panel := node as Control
	var view := get_viewport_rect().size
	var width := minf(max_w, view.x - SAFE * 2.0)
	var height := minf(max_h, view.y - SAFE * 2.0)
	panel.set_anchors_preset(Control.PRESET_CENTER)
	panel.anchor_left = 0.5
	panel.anchor_right = 0.5
	panel.anchor_top = 0.5
	panel.anchor_bottom = 0.5
	panel.offset_left = -width * 0.5
	panel.offset_right = width * 0.5
	panel.offset_top = -height * 0.5
	panel.offset_bottom = height * 0.5
	panel.custom_minimum_size = Vector2(minf(width, 280.0), minf(height, 120.0))
