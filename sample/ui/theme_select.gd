extends RefCounted

const DEFAULT_THEME := "res://ui/hexcore_theme.tres"
const CATALOG := "res://ui/themes.yaml"

static var _theme_cache: Dictionary = {}

static func catalog() -> Dictionary:
	var yaml := load("res://ui/yaml_config.gd")
	return yaml.load_map(CATALOG)

static func shipped_path(theme_id: String) -> String:
	var data := catalog()
	if theme_id == "" or theme_id == "default":
		theme_id = str(data.get("default", "gothic"))
	if data.has(theme_id):
		return str(data[theme_id])
	return ""

static func active_theme_path() -> String:
	var pack_api := HexcorePack.new()
	var mount: Dictionary = pack_api.get_mount()
	var path := str(mount.get("theme_path", ""))
	if path != "":
		return path
	var mapped := shipped_path(str(mount.get("theme", "")))
	if mapped != "":
		return mapped
	return DEFAULT_THEME

static func load_theme(path: String) -> Theme:
	if path == "":
		path = DEFAULT_THEME
	if _theme_cache.has(path):
		return _theme_cache[path]
	var loaded: Resource = null
	if path.begins_with("res://"):
		if ResourceLoader.exists(path):
			loaded = load(path)
		else:
			loaded = load(DEFAULT_THEME)
	elif FileAccess.file_exists(path):
		loaded = load(path)
	if loaded is Theme:
		var merged := _layer_over_base(loaded, path)
		_theme_cache[path] = merged
		return merged
	var fallback: Theme = load(DEFAULT_THEME)
	_theme_cache[path] = fallback
	return fallback

static func _layer_over_base(overlay: Theme, path: String) -> Theme:
	if path == DEFAULT_THEME or path.ends_with("hexcore_theme.tres"):
		return overlay
	var base: Theme = load(DEFAULT_THEME)
	if base == null:
		return overlay
	var merged: Theme = base.duplicate(true)
	for type_name in overlay.get_type_list():
		for color_name in overlay.get_color_list(type_name):
			merged.set_color(color_name, type_name, overlay.get_color(color_name, type_name))
		for constant_name in overlay.get_constant_list(type_name):
			merged.set_constant(constant_name, type_name, overlay.get_constant(constant_name, type_name))
		for font_name in overlay.get_font_list(type_name):
			merged.set_font(font_name, type_name, overlay.get_font(font_name, type_name))
		for font_size_name in overlay.get_font_size_list(type_name):
			merged.set_font_size(font_size_name, type_name, overlay.get_font_size(font_size_name, type_name))
		for style_name in overlay.get_stylebox_list(type_name):
			merged.set_stylebox(style_name, type_name, overlay.get_stylebox(style_name, type_name))
	if overlay.default_font != null:
		merged.default_font = overlay.default_font
	if overlay.default_font_size > 0:
		merged.default_font_size = overlay.default_font_size
	return merged

static func load_active_theme() -> Theme:
	return load_theme(active_theme_path())

static func apply_to_tree(root: Node, theme: Theme) -> void:
	if root == null or theme == null:
		return
	if root is Control:
		var control := root as Control
		if control.theme != null and control.theme != theme:
			control.theme = theme
	if root is Window:
		(root as Window).theme = theme
	for child in root.get_children():
		apply_to_tree(child, theme)

static func apply_active(root: Node) -> Theme:
	var theme := load_active_theme()
	apply_to_tree(root, theme)
	var tree := root.get_tree() if root != null else null
	if tree != null and tree.root != null:
		tree.root.theme = theme
	return theme
