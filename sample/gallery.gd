extends Node3D

const FIGURE := preload("res://unit_figure.gd")

func _ready() -> void:
	DisplayServer.window_set_title("Hexcore model gallery")
	_build_stage()
	_spawn_row(_monster_entries(), -2.2, 1.05)
	_spawn_row(_class_entries(), 1.8, 1.15)
	if OS.get_cmdline_user_args().has("--gallery-shot"):
		await get_tree().process_frame
		await get_tree().process_frame
		await get_tree().create_timer(0.6).timeout
		_save_shot()
		get_tree().quit()

func _build_stage() -> void:
	var env := WorldEnvironment.new()
	var environment := Environment.new()
	environment.background_mode = Environment.BG_COLOR
	environment.background_color = Color(0.12, 0.13, 0.16)
	environment.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	environment.ambient_light_color = Color(0.55, 0.56, 0.6)
	environment.ambient_light_energy = 0.7
	env.environment = environment
	add_child(env)
	var light := DirectionalLight3D.new()
	light.rotation_degrees = Vector3(-42, 35, 0)
	light.light_energy = 1.15
	add_child(light)
	var fill := DirectionalLight3D.new()
	fill.rotation_degrees = Vector3(-20, -140, 0)
	fill.light_energy = 0.35
	add_child(fill)
	var floor_mesh := MeshInstance3D.new()
	var plane := PlaneMesh.new()
	plane.size = Vector2(28, 16)
	floor_mesh.mesh = plane
	var mat := StandardMaterial3D.new()
	mat.albedo_color = Color(0.18, 0.19, 0.22)
	floor_mesh.material_override = mat
	add_child(floor_mesh)
	var camera := Camera3D.new()
	camera.current = true
	add_child(camera)
	camera.look_at_from_position(Vector3(0.0, 3.8, 7.2), Vector3(0.0, 0.85, -0.15))
	_caption("Tinted monster bases", Vector3(0.0, 2.6, -2.2))
	_caption("Twelve class bodies", Vector3(0.0, 2.6, 1.8))

func _monster_entries() -> Array:
	return [
		_base("goblin", "#6d8a3c"),
		_base("kobold", "#a33a2a"),
		_base("orc", "#4f7a3a"),
		_base("bugbear", "#8a5a32"),
		_base("skeleton", ""),
		_base("zombie", "#6b7a4a"),
		_base("wolf", ""),
		_base("giant_rat", "#6a5340"),
		_base("spider", "#3a3a3a"),
		_base("bat", "#4a3a4a"),
		_base("bear", "#6a4a32"),
		_base("ooze", "#5aaa4a"),
		_base("ogre", "#8a6a4a"),
		_base("cultist", "#4a2a4a"),
	]

func _class_entries() -> Array:
	return [
		_class_body("Barbarian", "barbarian", "#8a4a32", ["2H_Axe"]),
		_class_body("Bard", "rogue_hooded", "#7a4a8a", ["Knife"]),
		_class_body("Cleric", "knight", "#e6d38a", ["1H_Sword", "Badge_Shield"]),
		_class_body("Druid", "mage", "#4f7a3a", ["2H_Staff"]),
		_class_body("Fighter", "knight", "", ["1H_Sword", "Round_Shield"]),
		_class_body("Monk", "rogue_hooded", "#c4a15a", ["Knife"]),
		_class_body("Paladin", "knight", "#d8d0b0", ["1H_Sword", "Badge_Shield"]),
		_class_body("Ranger", "rogue_hooded", "#3f6a3a", ["1H_Crossbow"]),
		_class_body("Rogue", "rogue_hooded", "", ["Knife", "Knife_Offhand"]),
		_class_body("Sorcerer", "mage", "#a33a3a", ["1H_Wand"]),
		_class_body("Warlock", "mage", "#3a2a4a", ["Spellbook"]),
		_class_body("Wizard", "mage", "", ["2H_Staff"]),
	]

func _base(id: String, tint: String) -> Dictionary:
	var data := _load_base(id)
	if tint != "":
		data["tint"] = tint
	data["label"] = id
	return data

func _class_body(label: String, id: String, tint: String, keep: Array) -> Dictionary:
	var data := _load_base(id)
	data["label"] = label
	if tint != "":
		data["tint"] = tint
	data["keep"] = keep
	data["scale"] = 0.62
	return data

func _load_base(id: String) -> Dictionary:
	var path := ProjectSettings.globalize_path("res://").path_join("..").path_join("data/srd51/model_bases/%s.yaml" % id).simplify_path()
	var text := FileAccess.get_file_as_string(path)
	var data := {"path": "", "scale": 0.62, "width": 1.0, "tint": "", "keep": []}
	for line in text.split("\n"):
		var trimmed := line.strip_edges()
		if trimmed.begins_with("path:"):
			data["path"] = trimmed.substr(5).strip_edges()
		elif trimmed.begins_with("scale:"):
			data["scale"] = float(trimmed.substr(6).strip_edges())
		elif trimmed.begins_with("width:"):
			data["width"] = float(trimmed.substr(6).strip_edges())
		elif trimmed.begins_with("tint:"):
			data["tint"] = trimmed.substr(5).strip_edges().trim_prefix("\"").trim_suffix("\"")
		elif trimmed.begins_with("keep:"):
			var raw := trimmed.substr(5).strip_edges().trim_prefix("[").trim_suffix("]")
			var keep: Array = []
			if raw != "":
				for piece in raw.split(","):
					keep.append(piece.strip_edges())
			data["keep"] = keep
	return data

func _spawn_row(entries: Array, z: float, spacing: float) -> void:
	var start := -spacing * float(entries.size() - 1) * 0.5
	for i in entries.size():
		var entry: Dictionary = entries[i]
		var figure: Node3D = FIGURE.new()
		figure.position = Vector3(start + spacing * float(i), 0.0, z)
		add_child(figure)
		figure.setup(str(entry.get("label", "unit")), "enemy", {
			"name": str(entry.get("label", "")),
			"hp": 1,
			"max_hp": 1,
			"model": str(entry.get("path", "")),
			"model_scale": float(entry.get("scale", 0.62)),
			"model_width": float(entry.get("width", 1.0)),
			"model_tint": str(entry.get("tint", "")),
			"model_keep": entry.get("keep", []),
		})
		if figure.nameplate != null:
			figure.nameplate.visible = false
		_caption(str(entry.get("label", "")), figure.position + Vector3(0.0, 1.55, 0.15))

func _caption(text: String, pos: Vector3) -> void:
	var label := Label3D.new()
	label.text = text
	label.font_size = 28
	label.modulate = Color(0.92, 0.9, 0.82)
	label.billboard = BaseMaterial3D.BILLBOARD_ENABLED
	label.position = pos
	add_child(label)

func _save_shot() -> void:
	var image := get_viewport().get_texture().get_image()
	var dest := "/opt/cursor/artifacts/model_gallery.png"
	DirAccess.make_dir_recursive_absolute("/opt/cursor/artifacts")
	image.save_png(dest)
	print("HEXCORE_GALLERY_SHOT ", dest, " ", image.get_width(), "x", image.get_height())
