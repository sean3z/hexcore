extends RefCounted

const DEFAULT_THEME := "res://ui/hexcore_theme.tres"
const CATALOG := "res://ui/themes.yaml"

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
	return DEFAULT_THEME

static func load_theme(path: String) -> Theme:
	if path == "":
		path = DEFAULT_THEME
	if path.begins_with("res://"):
		if ResourceLoader.exists(path):
			return load(path)
		return load(DEFAULT_THEME)
	if FileAccess.file_exists(path):
		var loaded: Resource = load(path)
		if loaded is Theme:
			return loaded
	return load(DEFAULT_THEME)

static func load_active_theme() -> Theme:
	return load_theme(active_theme_path())

static func apply_to_tree(root: Node, theme: Theme) -> void:
	if root == null or theme == null:
		return
	if root is Control:
		var control := root as Control
		if control.theme != null:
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
