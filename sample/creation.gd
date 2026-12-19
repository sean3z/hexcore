extends Node3D

const STEPS := ["Race", "Class", "Background", "Abilities", "Skills", "Review"]
const ABILITY_KEYS := ["str", "dex", "con", "int", "wis", "cha"]
const STANDARD := [15, 14, 13, 12, 10, 8]

var creator
var headless := false
var creation_smoke := false
var coop_mode := false
var coop_actor := ""
var step := 0
var races: Array = []
var classes: Array = []
var backgrounds: Array = []
var draft: Dictionary = {}
var sheet: Dictionary = {}
var status := ""
var figure: Node3D
var ui: CanvasLayer
var title: Label
var body: VBoxContainer
var detail: RichTextLabel
var error_label: Label
var next_button: Button
var back_button: Button
var level_panel: PanelContainer
var pending_level_choice: Dictionary = {}

signal submitted(draft_json: String)

func _ready() -> void:
	headless = DisplayServer.get_name() == "headless"
	_parse_args()
	_build_world()
	_build_ui()
	creator = HexcoreCreator.new()
	var loaded: Dictionary = creator.load_catalog(_data_root(), 42)
	if not loaded.get("ok", false):
		status = "Failed to load catalog: %s" % loaded.get("error", "")
		error_label.text = status
		return
	races = loaded.get("races", [])
	classes = loaded.get("classes", [])
	backgrounds = loaded.get("backgrounds", [])
	_reset_draft()
	_refresh()
	print("HEXCORE_CREATION_READY")
	if creation_smoke or (headless and not coop_mode):
		_run_smoke()

func _parse_args() -> void:
	for arg in OS.get_cmdline_user_args():
		if arg == "--creation-smoke":
			creation_smoke = true
		elif arg.begins_with("--coop-actor="):
			coop_mode = true
			coop_actor = arg.get_slice("=", 1)

func _data_root() -> String:
	return ProjectSettings.globalize_path("res://").path_join("..").path_join("data").simplify_path()

func _reset_draft() -> void:
	draft = {
		"name": "Ryn",
		"race": "human",
		"subrace": "",
		"class": "fighter",
		"background": "acolyte",
		"ability_method": "standard_array",
		"abilities": {"str": 15, "dex": 14, "con": 13, "int": 8, "wis": 12, "cha": 10},
		"rolled_scores": [],
		"skills": ["athletics", "perception"],
		"racial_skills": [],
		"expertise": [],
		"equipment_choices": [0, 0, 1, 0],
		"equipment_picks": [],
		"fighting_style": "defense",
		"subclass": "",
		"cantrips": [],
		"spells": [],
		"racial_cantrip": "",
		"languages": [],
		"tool_choice": "",
		"flexible_abilities": [],
	}

func _build_world() -> void:
	var env := WorldEnvironment.new()
	var environment := Environment.new()
	environment.background_mode = Environment.BG_COLOR
	environment.background_color = Color(0.02, 0.018, 0.03)
	environment.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	environment.ambient_light_color = Color(0.18, 0.14, 0.12)
	environment.ambient_light_energy = 0.45
	environment.glow_enabled = true
	environment.glow_intensity = 0.4
	environment.tonemap_mode = Environment.TONE_MAPPER_FILMIC
	env.environment = environment
	add_child(env)

	var key := SpotLight3D.new()
	key.position = Vector3(2.4, 4.2, 3.2)
	key.look_at_from_position(key.position, Vector3(0, 1.1, 0))
	key.light_energy = 8.0
	key.light_color = Color(1.0, 0.86, 0.7)
	key.spot_range = 16.0
	key.shadow_enabled = true
	add_child(key)

	var fill := OmniLight3D.new()
	fill.position = Vector3(-2.5, 2.2, 1.5)
	fill.light_energy = 1.4
	fill.light_color = Color(0.45, 0.55, 0.85)
	add_child(fill)

	var floor_mesh := MeshInstance3D.new()
	var plane := PlaneMesh.new()
	plane.size = Vector2(18, 18)
	floor_mesh.mesh = plane
	var floor_mat := StandardMaterial3D.new()
	floor_mat.albedo_color = Color(0.08, 0.07, 0.09)
	floor_mat.roughness = 0.85
	floor_mesh.material_override = floor_mat
	add_child(floor_mesh)

	var pedestal := MeshInstance3D.new()
	var cyl := CylinderMesh.new()
	cyl.top_radius = 1.15
	cyl.bottom_radius = 1.35
	cyl.height = 0.28
	pedestal.mesh = cyl
	pedestal.position = Vector3(0, 0.14, 0)
	var ped_mat := StandardMaterial3D.new()
	ped_mat.albedo_color = Color(0.22, 0.18, 0.12)
	ped_mat.metallic = 0.35
	pedestal.material_override = ped_mat
	add_child(pedestal)

	figure = Node3D.new()
	figure.position = Vector3(0, 0.28, 0)
	add_child(figure)
	_rebuild_figure()

	var camera := Camera3D.new()
	camera.position = Vector3(0.0, 1.7, 4.4)
	camera.look_at_from_position(camera.position, Vector3(0, 1.15, 0))
	add_child(camera)

func _rebuild_figure() -> void:
	for child in figure.get_children():
		child.queue_free()
	var race := str(draft.get("race", "human"))
	var class_id := str(draft.get("class", "fighter"))
	var height := 1.7
	if race == "halfling" or race == "gnome":
		height = 1.15
	elif race == "dwarf":
		height = 1.4
	var body_mesh := MeshInstance3D.new()
	var capsule := CapsuleMesh.new()
	capsule.radius = 0.28
	capsule.height = height
	body_mesh.mesh = capsule
	body_mesh.position = Vector3(0, height * 0.5, 0)
	var mat := StandardMaterial3D.new()
	mat.albedo_color = _class_color(class_id)
	mat.roughness = 0.45
	body_mesh.material_override = mat
	figure.add_child(body_mesh)
	var head := MeshInstance3D.new()
	var sphere := SphereMesh.new()
	sphere.radius = 0.18
	head.mesh = sphere
	head.position = Vector3(0, height + 0.08, 0)
	head.material_override = mat
	figure.add_child(head)

func _class_color(class_id: String) -> Color:
	match class_id:
		"wizard":
			return Color(0.32, 0.38, 0.78)
		"cleric":
			return Color(0.78, 0.72, 0.42)
		"rogue":
			return Color(0.28, 0.32, 0.3)
		_:
			return Color(0.62, 0.28, 0.22)

func _build_ui() -> void:
	ui = CanvasLayer.new()
	add_child(ui)
	var root := Control.new()
	root.set_anchors_preset(Control.PRESET_FULL_RECT)
	ui.add_child(root)

	var left := PanelContainer.new()
	left.position = Vector2(24, 24)
	left.custom_minimum_size = Vector2(320, 780)
	root.add_child(left)
	var left_box := VBoxContainer.new()
	left.add_child(left_box)
	title = Label.new()
	title.text = "Create a Character"
	title.add_theme_font_size_override("font_size", 22)
	left_box.add_child(title)
	body = VBoxContainer.new()
	left_box.add_child(body)

	var right := PanelContainer.new()
	right.set_anchors_preset(Control.PRESET_RIGHT_WIDE)
	right.offset_left = -360
	right.offset_right = -24
	right.offset_top = 24
	right.offset_bottom = -24
	root.add_child(right)
	detail = RichTextLabel.new()
	detail.bbcode_enabled = true
	detail.fit_content = false
	detail.custom_minimum_size = Vector2(320, 780)
	right.add_child(detail)

	error_label = Label.new()
	error_label.position = Vector2(360, 820)
	error_label.add_theme_color_override("font_color", Color(0.95, 0.55, 0.4))
	root.add_child(error_label)

	back_button = Button.new()
	back_button.text = "Back"
	back_button.position = Vector2(360, 860)
	back_button.pressed.connect(_back)
	root.add_child(back_button)
	next_button = Button.new()
	next_button.text = "Next"
	next_button.position = Vector2(460, 860)
	next_button.pressed.connect(_next)
	root.add_child(next_button)

	level_panel = PanelContainer.new()
	level_panel.visible = false
	level_panel.position = Vector2(360, 200)
	level_panel.custom_minimum_size = Vector2(420, 280)
	root.add_child(level_panel)

func _refresh() -> void:
	_rebuild_figure()
	for child in body.get_children():
		child.queue_free()
	var step_label := Label.new()
	step_label.text = "Step %d / %d  ·  %s" % [step + 1, STEPS.size(), STEPS[step]]
	body.add_child(step_label)
	match step:
		0:
			_step_race()
		1:
			_step_class()
		2:
			_step_background()
		3:
			_step_abilities()
		4:
			_step_skills()
		_:
			_step_review()
	_refresh_detail()
	back_button.disabled = step == 0
	next_button.text = "Create" if step == STEPS.size() - 1 else "Next"

func _add_option_buttons(items: Array, current: String, setter: Callable) -> void:
	for item in items:
		var id := str(item.get("id", item) if typeof(item) == TYPE_DICTIONARY else item)
		var label := str(item.get("name", id) if typeof(item) == TYPE_DICTIONARY else item)
		var button := Button.new()
		button.text = label
		button.toggle_mode = true
		button.button_pressed = id == current
		button.pressed.connect(func():
			setter.call(id)
			_refresh()
		)
		body.add_child(button)

func _step_race() -> void:
	_add_option_buttons(races, str(draft.get("race", "")), func(id):
		draft["race"] = id
		var race: Dictionary = creator.get_race(id)
		var subs: Array = race.get("subraces", [])
		draft["subrace"] = str(subs[0].get("id", "")) if subs.size() > 0 else ""
		draft["racial_cantrip"] = "srd51.light" if str(draft["subrace"]) == "high_elf" else ""
		draft["flexible_abilities"] = ["str", "dex"] if id == "half_elf" else []
		draft["racial_skills"] = ["stealth", "perception"] if id == "half_elf" else []
	)
	var race: Dictionary = creator.get_race(str(draft.get("race", "")))
	for sub in race.get("subraces", []):
		var button := Button.new()
		button.text = "Subrace: %s" % sub.get("name", "")
		button.pressed.connect(func():
			draft["subrace"] = str(sub.get("id", ""))
			draft["racial_cantrip"] = "srd51.light" if str(draft["subrace"]) == "high_elf" else ""
			_refresh()
		)
		body.add_child(button)

func _step_class() -> void:
	_add_option_buttons(classes, str(draft.get("class", "")), func(id):
		draft["class"] = id
		_apply_class_defaults(id)
	)

func _apply_class_defaults(class_id: String) -> void:
	var info: Dictionary = creator.get_class(class_id)
	var picks: Array = info.get("skill_choices", [])
	var need := int(info.get("skill_choice_count", 0))
	draft["skills"] = picks.slice(0, need)
	draft["expertise"] = []
	if int(info.get("expertise_count", 0)) > 0 and draft["skills"].size() >= 2:
		draft["expertise"] = [draft["skills"][0], draft["skills"][1]]
	draft["fighting_style"] = "defense" if class_id == "fighter" else ""
	draft["subclass"] = "life" if class_id == "cleric" else ""
	var bundles: Array = info.get("starting_equipment", [])
	var choices: Array = []
	for _i in bundles.size():
		choices.append(0)
	draft["equipment_choices"] = choices
	draft["cantrips"] = []
	draft["spells"] = []
	if class_id == "wizard":
		draft["cantrips"] = ["srd51.fire_bolt", "srd51.ray_of_frost", "srd51.mage_hand"]
		draft["spells"] = ["srd51.magic_missile", "srd51.shield", "srd51.detect_magic", "srd51.mage_armor", "srd51.sleep", "srd51.burning_hands"]
		draft["abilities"] = {"str": 8, "dex": 14, "con": 13, "int": 15, "wis": 12, "cha": 10}
	elif class_id == "cleric":
		draft["cantrips"] = ["srd51.sacred_flame", "srd51.guidance", "srd51.spare_the_dying"]
		draft["spells"] = ["srd51.guiding_bolt", "srd51.healing_word", "srd51.shield_of_faith", "srd51.sanctuary"]
		draft["abilities"] = {"str": 15, "dex": 10, "con": 13, "int": 8, "wis": 14, "cha": 12}
		draft["ability_method"] = "standard_array"
	elif class_id == "rogue":
		draft["abilities"] = {"str": 8, "dex": 15, "con": 14, "int": 12, "wis": 10, "cha": 13}
	else:
		draft["abilities"] = {"str": 15, "dex": 14, "con": 13, "int": 8, "wis": 12, "cha": 10}

func _step_background() -> void:
	_add_option_buttons(backgrounds, str(draft.get("background", "")), func(id):
		draft["background"] = id
	)

func _step_abilities() -> void:
	for method in ["standard_array", "point_buy", "rolled"]:
		var button := Button.new()
		button.text = method.replace("_", " ").capitalize()
		button.pressed.connect(func():
			draft["ability_method"] = method
			if method == "rolled":
				var rolled: Dictionary = creator.roll_ability_scores()
				draft["rolled_scores"] = rolled.get("scores", [])
				var scores: Array = draft["rolled_scores"]
				if scores.size() == 6:
					draft["abilities"] = {"str": scores[0], "dex": scores[1], "con": scores[2], "int": scores[3], "wis": scores[4], "cha": scores[5]}
			elif method == "point_buy":
				draft["abilities"] = {"str": 15, "dex": 14, "con": 13, "int": 12, "wis": 10, "cha": 8}
			_refresh()
		)
		body.add_child(button)
	var abilities: Dictionary = draft.get("abilities", {})
	for key in ABILITY_KEYS:
		var row := HBoxContainer.new()
		var label := Label.new()
		label.text = "%s  %s" % [key.to_upper(), abilities.get(key, 10)]
		label.custom_minimum_size = Vector2(90, 0)
		row.add_child(label)
		var minus := Button.new()
		minus.text = "-"
		minus.pressed.connect(func():
			abilities[key] = int(abilities.get(key, 10)) - 1
			draft["abilities"] = abilities
			_refresh()
		)
		row.add_child(minus)
		var plus := Button.new()
		plus.text = "+"
		plus.pressed.connect(func():
			abilities[key] = int(abilities.get(key, 10)) + 1
			draft["abilities"] = abilities
			_refresh()
		)
		row.add_child(plus)
		body.add_child(row)

func _step_skills() -> void:
	var info: Dictionary = creator.get_class(str(draft.get("class", "fighter")))
	var selected: Array = draft.get("skills", []).duplicate()
	for skill in info.get("skill_choices", []):
		var button := Button.new()
		button.text = str(skill)
		button.toggle_mode = true
		button.button_pressed = selected.has(skill)
		button.pressed.connect(func():
			if selected.has(skill):
				selected.erase(skill)
			else:
				selected.append(skill)
			draft["skills"] = selected
			_refresh()
		)
		body.add_child(button)

func _step_review() -> void:
	var name_edit := LineEdit.new()
	name_edit.text = str(draft.get("name", ""))
	name_edit.text_changed.connect(func(value): draft["name"] = value)
	body.add_child(name_edit)
	var save := Button.new()
	save.text = "Save JSON"
	save.pressed.connect(_save_sheet)
	body.add_child(save)
	var load := Button.new()
	load.text = "Load JSON"
	load.pressed.connect(_load_sheet)
	body.add_child(load)
	var level := Button.new()
	level.text = "Open Level Up"
	level.pressed.connect(_show_level_up)
	body.add_child(level)

func _refresh_detail() -> void:
	var race: Dictionary = creator.get_race(str(draft.get("race", "human")))
	var class_info: Dictionary = creator.get_class(str(draft.get("class", "fighter")))
	var background: Dictionary = creator.get_background(str(draft.get("background", "acolyte")))
	var text := "[b]%s[/b]\n%s %s\n%s\n\nAbilities\n" % [
		draft.get("name", ""),
		race.get("name", ""),
		class_info.get("name", ""),
		background.get("name", ""),
	]
	var abilities: Dictionary = draft.get("abilities", {})
	for key in ABILITY_KEYS:
		text += "%s %s\n" % [key.to_upper(), abilities.get(key, 10)]
	text += "\nSkills: %s\n" % str(draft.get("skills", []))
	if sheet.get("ok", false) or sheet.has("max_hp"):
		text += "\nHP %s  AC %s  PB +%s\nLevel %s" % [
			sheet.get("max_hp", ""), sheet.get("armor_class", ""),
			sheet.get("proficiency_bonus", ""), sheet.get("level", 1)
		]
	detail.text = text

func _back() -> void:
	step = max(step - 1, 0)
	_refresh()

func _next() -> void:
	if step < STEPS.size() - 1:
		step += 1
		_refresh()
		return
	_create_character()

func _create_character() -> void:
	var built: Dictionary = creator.build_character(draft)
	if not built.get("ok", false):
		error_label.text = str(built.get("error", "invalid character"))
		return
	sheet = built.get("sheet", built)
	error_label.text = "Created %s" % sheet.get("name", "")
	_refresh_detail()
	print("HEXCORE_CHARACTER_CREATED")
	if coop_mode:
		submitted.emit(creator.draft_to_json(draft))

func _save_sheet() -> void:
	if sheet.is_empty():
		_create_character()
	var path := "user://%s.json" % str(sheet.get("name", "character"))
	var saved: Dictionary = creator.save_sheet(sheet, path)
	error_label.text = "Saved %s" % saved.get("path", path)

func _load_sheet() -> void:
	var path := "user://%s.json" % str(draft.get("name", "character"))
	var loaded: Dictionary = creator.load_sheet(path)
	if loaded.get("ok", false):
		sheet = loaded
		error_label.text = "Loaded %s" % loaded.get("name", "")
		_refresh_detail()

func _show_level_up() -> void:
	if sheet.is_empty():
		_create_character()
	level_panel.visible = true
	for child in level_panel.get_children():
		child.queue_free()
	var box := VBoxContainer.new()
	level_panel.add_child(box)
	var label := Label.new()
	label.text = "Level up %s (%s)" % [sheet.get("name", ""), sheet.get("level", 1)]
	box.add_child(label)
	var avg := Button.new()
	avg.text = "Average HP"
	avg.pressed.connect(func(): _level_once(false))
	box.add_child(avg)
	var rolled := Button.new()
	rolled.text = "Roll HP"
	rolled.pressed.connect(func(): _level_once(true))
	box.add_child(rolled)

func _level_choice(roll_hp: bool) -> Dictionary:
	var class_id := str(sheet.get("class", "fighter"))
	var next := int(sheet.get("level", 1)) + 1
	var choice := {
		"roll_hp": roll_hp,
		"subclass": "",
		"take_feat": false,
		"asi_one": "con",
		"asi_one_amount": 0,
		"asi_two": "dex",
		"asi_two_amount": 0,
		"new_cantrips": [],
		"new_spells": [],
	}
	if class_id == "wizard" and next == 2:
		choice["subclass"] = "evocation"
	if class_id == "fighter" and next == 3:
		choice["subclass"] = "champion"
	if class_id == "rogue" and next == 3:
		choice["subclass"] = "thief"
	if next == 4:
		choice["asi_one_amount"] = 2
	if class_id == "wizard":
		if next == 2:
			choice["new_spells"] = ["srd51.charm_person", "srd51.thunderwave"]
		elif next == 3:
			choice["new_spells"] = ["srd51.scorching_ray", "srd51.misty_step"]
		elif next == 4:
			choice["new_cantrips"] = ["srd51.prestidigitation"]
			choice["new_spells"] = ["srd51.invisibility", "srd51.mirror_image"]
		elif next == 5:
			choice["new_spells"] = ["srd51.fireball", "srd51.counterspell"]
	if class_id == "cleric" and next == 4:
		choice["new_cantrips"] = ["srd51.light"]
	return choice

func _level_once(roll_hp: bool) -> void:
	var next := int(sheet.get("level", 1)) + 1
	var awarded: Dictionary = creator.award_xp(sheet, creator.xp_for_level(next) - int(sheet.get("xp", 0)))
	if not awarded.get("ok", false):
		error_label.text = str(awarded.get("error", "xp failed"))
		return
	sheet = awarded.get("sheet", awarded)
	var leveled: Dictionary = creator.apply_level_up(sheet, _level_choice(roll_hp))
	if not leveled.get("ok", false):
		error_label.text = str(leveled.get("error", "level up failed"))
		return
	sheet = leveled.get("sheet", leveled)
	error_label.text = "Now level %s" % sheet.get("level", 1)
	_refresh_detail()
	_show_level_up()

func _run_smoke() -> void:
	_apply_class_defaults("fighter")
	draft["race"] = "human"
	draft["class"] = "fighter"
	draft["background"] = "acolyte"
	draft["name"] = "Smoke Fighter"
	var built: Dictionary = creator.build_character(draft)
	if not built.get("ok", false):
		push_error("creation smoke build failed: %s" % str(built.get("errors", built.get("error", ""))))
		print("HEXCORE_CREATION_SMOKE_FAILED")
		get_tree().quit()
		return
	sheet = built.get("sheet", built)
	var path := "user://smoke_fighter.json"
	creator.save_sheet(sheet, path)
	var loaded: Dictionary = creator.load_sheet(path)
	if not loaded.get("ok", false) or int(loaded.get("level", 0)) != 1:
		print("HEXCORE_CREATION_SMOKE_FAILED")
		get_tree().quit()
		return
	sheet = loaded
	for _i in 4:
		_level_once(false)
		if int(sheet.get("level", 0)) != _i + 2:
			push_error("level up failed at %s: %s" % [_i + 2, error_label.text])
			print("HEXCORE_CREATION_SMOKE_FAILED")
			get_tree().quit()
			return
	print("HEXCORE_CREATION_SMOKE_OK")
	get_tree().quit()
