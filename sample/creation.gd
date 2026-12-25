extends Node3D

signal submitted(draft_json: String)
signal step_changed(step_id: String, index: int)
signal choice_made(step_id: String, key: String, value: Variant)
signal character_created(sheet: Dictionary)
signal level_up_started(sheet: Dictionary)
signal level_up_completed(sheet: Dictionary)

@export var steps_config := "res://ui/creation_steps.yaml"
@export var stage_config := "res://ui/creation_stage.yaml"
@export var step_scenes: Array[String] = []
@export var skip_steps: Array[String] = []

var creator
var headless := false
var creation_smoke := false
var creation_shot := false
var coop_mode := false
var coop_actor := ""
var step := 0
var steps: Array = []
var races: Array = []
var classes: Array = []
var backgrounds: Array = []
var draft: Dictionary = {}
var sheet: Dictionary = {}
var figure: Node3D
var stage: Dictionary = {}
var shell: Control
var current_step: Node
var level_view: Node

func _ready() -> void:
	headless = DisplayServer.get_name() == "headless"
	DisplayServer.window_set_title("Hexcore Sample")
	_parse_args()
	_setup_world()
	shell = $UI
	load("res://ui/theme_select.gd").apply_active(self)
	shell.back_button.pressed.connect(_back)
	shell.next_button.pressed.connect(_next)
	creator = HexcoreCreator.new()
	var loaded: Dictionary = creator.load_catalog(_data_root(), 42)
	if not loaded.get("ok", false):
		shell.error_label.text = "Failed to load catalog: %s" % loaded.get("error", "")
		return
	races = loaded.get("races", [])
	classes = loaded.get("classes", [])
	backgrounds = loaded.get("backgrounds", [])
	_load_steps()
	_reset_draft()
	refresh_defaults(true)
	_show_step()
	print("HEXCORE_CREATION_READY")
	if creation_shot:
		await get_tree().process_frame
		await get_tree().process_frame
		var image := get_viewport().get_texture().get_image()
		DirAccess.make_dir_recursive_absolute("/opt/cursor/artifacts")
		if image != null:
			image.save_png("/opt/cursor/artifacts/character_creation.png")
		print("THEME_SHOT character_creation")
		get_tree().quit()
		return
	if creation_smoke or (headless and not coop_mode):
		_run_smoke()

func _parse_args() -> void:
	for arg in OS.get_cmdline_user_args():
		if arg == "--creation-smoke":
			creation_smoke = true
		elif arg == "--creation-shot":
			creation_shot = true
		elif arg.begins_with("--coop-actor="):
			coop_mode = true
			coop_actor = arg.get_slice("=", 1)

func _data_root() -> String:
	return ProjectSettings.globalize_path("res://").path_join("..").path_join("data").simplify_path()

func _load_steps() -> void:
	steps.clear()
	if not step_scenes.is_empty():
		for i in step_scenes.size():
			steps.append({"id": "step_%d" % i, "title": "Step", "scene": step_scenes[i]})
	else:
		var path := ProjectSettings.globalize_path(steps_config)
		var text := FileAccess.get_file_as_string(path)
		var current := {}
		for line in text.split("\n"):
			var trimmed := line.strip_edges()
			if trimmed.begins_with("- id:"):
				if not current.is_empty():
					steps.append(current)
				current = {"id": trimmed.get_slice(":", 1).strip_edges()}
			elif trimmed.begins_with("title:"):
				current["title"] = trimmed.substr(trimmed.find(":") + 1).strip_edges()
			elif trimmed.begins_with("scene:"):
				current["scene"] = trimmed.substr(trimmed.find(":") + 1).strip_edges()
		if not current.is_empty():
			steps.append(current)
	var kept: Array = []
	for entry in steps:
		if skip_steps.has(str(entry.get("id", ""))):
			continue
		kept.append(entry)
	steps = kept

func add_step(id: String, title: String, scene: String, index: int = -1) -> void:
	var entry := {"id": id, "title": title, "scene": scene}
	if index < 0 or index >= steps.size():
		steps.append(entry)
	else:
		steps.insert(index, entry)

func skip_step(id: String) -> void:
	if not skip_steps.has(id):
		skip_steps.append(id)
	_load_steps()
	step = clamp(step, 0, max(steps.size() - 1, 0))
	_show_step()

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

func set_choice(key: String, value: Variant) -> void:
	draft[key] = value
	var step_id := str(steps[step].get("id", "")) if step < steps.size() else ""
	choice_made.emit(step_id, key, value)
	if key in ["race", "subrace", "class", "background", "abilities", "ability_method"]:
		refresh_defaults(false)
	_rebuild_figure()
	_refresh_detail()
	_refresh_current_step()
	_clear_error_if_fixed()

func readable_skill(skill: String) -> String:
	var parts := skill.split("_")
	for i in parts.size():
		parts[i] = parts[i].capitalize()
	return " ".join(parts)

func readable_skills(skills: Array) -> String:
	var names: PackedStringArray = []
	for skill in skills:
		names.append(readable_skill(str(skill)))
	return ", ".join(names)

func apply_class_defaults(class_id: String) -> void:
	draft["class"] = class_id
	var info: Dictionary = creator.get_class(class_id)
	draft["expertise"] = []
	draft["fighting_style"] = "defense" if class_id in ["fighter", "paladin", "ranger"] else ""
	if class_id == "cleric":
		draft["subclass"] = "life"
	elif class_id == "sorcerer":
		draft["subclass"] = "draconic"
	elif class_id == "warlock":
		draft["subclass"] = "fiend"
	else:
		draft["subclass"] = ""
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
		draft["abilities"] = {"str": 15, "dex": 10, "con": 13, "int": 8, "wis": 14, "cha": 12}
		draft["ability_method"] = "standard_array"
	elif class_id == "rogue" or class_id == "monk" or class_id == "ranger":
		draft["abilities"] = {"str": 8, "dex": 15, "con": 14, "int": 12, "wis": 10, "cha": 13}
	elif class_id == "bard" or class_id == "sorcerer" or class_id == "warlock":
		draft["abilities"] = {"str": 8, "dex": 14, "con": 13, "int": 12, "wis": 10, "cha": 15}
	elif class_id == "druid":
		draft["abilities"] = {"str": 8, "dex": 14, "con": 13, "int": 12, "wis": 15, "cha": 10}
	else:
		draft["abilities"] = {"str": 15, "dex": 14, "con": 13, "int": 8, "wis": 12, "cha": 10}
	refresh_defaults(true)
	_rebuild_figure()
	_refresh_detail()
	_refresh_current_step()
	_clear_error_if_fixed()

func apply_race_defaults(race_id: String) -> void:
	draft["race"] = race_id
	var race: Dictionary = creator.get_race(race_id)
	var subs: Array = race.get("subraces", [])
	draft["subrace"] = str(subs[0].get("id", "")) if subs.size() > 0 else ""
	draft["racial_cantrip"] = "srd51.light" if str(draft.get("subrace", "")) == "high_elf" else ""
	draft["flexible_abilities"] = ["str", "dex"] if race_id == "half_elf" else []
	draft["racial_skills"] = []
	if race_id == "dwarf":
		draft["tool_choice"] = "smiths_tools"
	refresh_defaults(true)
	_rebuild_figure()
	_refresh_detail()
	_refresh_current_step()
	_clear_error_if_fixed()

func granted_skills() -> Array:
	var granted: Array = []
	var race: Dictionary = creator.get_race(str(draft.get("race", "human")))
	for skill in race.get("skill_proficiencies", []):
		if not granted.has(skill):
			granted.append(skill)
	var background: Dictionary = creator.get_background(str(draft.get("background", "acolyte")))
	for skill in background.get("skills", []):
		if not granted.has(skill):
			granted.append(skill)
	for skill in draft.get("racial_skills", []):
		if not granted.has(skill):
			granted.append(skill)
	return granted

func _class_casts_spells(info: Dictionary) -> bool:
	var kind := str(info.get("spellcasting", "none"))
	return kind == "full" or kind == "half" or kind == "pact"

func prepared_spell_max() -> int:
	var info: Dictionary = creator.get_class(str(draft.get("class", "fighter")))
	var kind := str(info.get("spellcasting", "none"))
	if kind != "full" and kind != "pact":
		return 0
	if str(draft.get("class", "")) == "wizard":
		var books: Array = info.get("spellbook_spells", [6])
		return int(books[0]) if books.size() > 0 else 6
	var ability_key := str(info.get("spellcasting_ability", "wis"))
	var score := int(draft.get("abilities", {}).get(ability_key, 10))
	score += _racial_bonus(ability_key)
	var modifier := int(floor(float(score - 10) / 2.0))
	return max(1, modifier + 1)

func _racial_bonus(ability_key: String) -> int:
	var race: Dictionary = creator.get_race(str(draft.get("race", "human")))
	var bonus := int(race.get("ability_bonuses", {}).get(ability_key, 0))
	var sub_id := str(draft.get("subrace", ""))
	for sub in race.get("subraces", []):
		if str(sub.get("id", "")) == sub_id:
			bonus += int(sub.get("ability_bonuses", {}).get(ability_key, 0))
	if str(draft.get("race", "")) == "half_elf" and ability_key in draft.get("flexible_abilities", []):
		bonus += 1
	return bonus

func refresh_defaults(reset_skills: bool) -> void:
	var class_id := str(draft.get("class", "fighter"))
	var info: Dictionary = creator.get_class(class_id)
	var granted := granted_skills()
	var available: Array = []
	for skill in info.get("skill_choices", []):
		if not granted.has(skill):
			available.append(skill)
	var need := int(info.get("skill_choice_count", 0))
	var selected: Array = []
	if not reset_skills:
		for skill in draft.get("skills", []):
			if available.has(skill) and not selected.has(skill):
				selected.append(skill)
	for skill in available:
		if selected.size() >= need:
			break
		if not selected.has(skill):
			selected.append(skill)
	draft["skills"] = selected
	_refresh_racial_skills()
	if int(info.get("expertise_count", 0)) > 0:
		var proficient: Array = granted.duplicate()
		for skill in selected:
			if not proficient.has(skill):
				proficient.append(skill)
		draft["expertise"] = proficient.slice(0, int(info.get("expertise_count", 0)))
	else:
		draft["expertise"] = []
	_refresh_spell_defaults()

func _refresh_racial_skills() -> void:
	var race: Dictionary = creator.get_race(str(draft.get("race", "human")))
	var need := int(race.get("skill_choice_count", 0))
	if need <= 0:
		draft["racial_skills"] = []
		return
	var blocked: Array = []
	for skill in race.get("skill_proficiencies", []):
		blocked.append(skill)
	var background: Dictionary = creator.get_background(str(draft.get("background", "acolyte")))
	for skill in background.get("skills", []):
		blocked.append(skill)
	for skill in draft.get("skills", []):
		blocked.append(skill)
	var picked: Array = []
	for skill in draft.get("racial_skills", []):
		if not blocked.has(skill) and not picked.has(skill):
			picked.append(skill)
	var pool := ["stealth", "perception", "persuasion", "insight", "investigation", "sleight_of_hand", "acrobatics", "deception"]
	for skill in pool:
		if picked.size() >= need:
			break
		if not blocked.has(skill) and not picked.has(skill):
			picked.append(skill)
	draft["racial_skills"] = picked

func _refresh_spell_defaults() -> void:
	var class_id := str(draft.get("class", "fighter"))
	var info: Dictionary = creator.get_class(class_id)
	if not _class_casts_spells(info):
		draft["cantrips"] = []
		draft["spells"] = []
		return
	var cantrip_need := 0
	var known: Array = info.get("cantrips_known", [])
	if known.size() > 0:
		cantrip_need = int(known[0])
	var cantrips: Array = draft.get("cantrips", []).duplicate()
	if cantrips.size() < cantrip_need:
		for item in creator.list_spells(class_id, 0):
			var spell_id := str(item.get("id", ""))
			if not cantrips.has(spell_id):
				cantrips.append(spell_id)
			if cantrips.size() >= cantrip_need:
				break
	draft["cantrips"] = cantrips.slice(0, cantrip_need)
	var need := prepared_spell_max()
	var spells: Array = []
	for spell_id in draft.get("spells", []):
		if not spells.has(spell_id):
			spells.append(spell_id)
	if class_id == "cleric":
		for domain in ["srd51.bless", "srd51.cure_wounds"]:
			pass
	for item in creator.list_spells(class_id, 1):
		var spell_id := str(item.get("id", ""))
		if spells.size() >= need:
			break
		if not spells.has(spell_id):
			spells.append(spell_id)
	draft["spells"] = spells.slice(0, need)

func _refresh_current_step() -> void:
	if current_step != null and current_step.has_method("refresh"):
		if str(steps[step].get("id", "")) == "review" and current_step.has_method("refresh_summary"):
			current_step.refresh_summary()
		else:
			current_step.refresh()

func _clear_error_if_fixed() -> void:
	if shell == null or creator == null:
		return
	var checked: Dictionary = creator.validate_draft(draft)
	if checked.get("ok", false) and str(shell.error_label.text).begins_with("Created ") == false:
		if str(shell.error_label.text) != "" and not str(shell.error_label.text).begins_with("Saved ") and not str(shell.error_label.text).begins_with("Loaded ") and not str(shell.error_label.text).begins_with("Now level"):
			shell.error_label.text = tr("")

func _setup_world() -> void:
	stage = _load_stage()
	var environment := Environment.new()
	environment.background_mode = Environment.BG_COLOR
	environment.background_color = _stage_color("background", Color(0.027, 0.024, 0.039))
	environment.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	environment.ambient_light_color = _stage_color("ambient", Color(0.165, 0.133, 0.110))
	environment.ambient_light_energy = float(stage.get("ambient_energy", 0.42))
	$WorldEnvironment.environment = environment
	var plane := PlaneMesh.new()
	plane.size = Vector2(18, 18)
	$Floor.mesh = plane
	var floor_mat := StandardMaterial3D.new()
	floor_mat.albedo_color = _stage_color("floor", Color(0.071, 0.063, 0.078))
	$Floor.material_override = floor_mat
	var cyl := CylinderMesh.new()
	cyl.top_radius = float(stage.get("pedestal_top", 1.35))
	cyl.bottom_radius = float(stage.get("pedestal_bottom", 1.55))
	cyl.height = 0.28
	$Pedestal.mesh = cyl
	var pedestal_mat := StandardMaterial3D.new()
	var pedestal_color := _stage_color("pedestal", Color(0.604, 0.518, 0.408))
	pedestal_mat.albedo_color = pedestal_color
	pedestal_mat.roughness = float(stage.get("pedestal_roughness", 0.82))
	pedestal_mat.emission_enabled = true
	pedestal_mat.emission = pedestal_color
	pedestal_mat.emission_energy_multiplier = float(stage.get("pedestal_emission", 0.18))
	$Pedestal.material_override = pedestal_mat
	$KeyLight.light_energy = float(stage.get("key_light_energy", 3.6))
	$FillLight.light_energy = float(stage.get("fill_light_energy", 0.9))
	var camera: Camera3D = $Camera3D
	camera.position = Vector3(
		float(stage.get("camera_x", 0.0)),
		float(stage.get("camera_y", 1.28)),
		float(stage.get("camera_z", 2.55))
	)
	camera.look_at(Vector3(
		float(stage.get("look_x", 0.0)),
		float(stage.get("look_y", 0.92)),
		float(stage.get("look_z", 0.0))
	))
	figure = $Figure
	_rebuild_figure()

func _stage_colors_applied() -> bool:
	var pedestal := $Pedestal.material_override as StandardMaterial3D
	var floor_mat := $Floor.material_override as StandardMaterial3D
	if pedestal == null or floor_mat == null:
		return false
	var expected_pedestal := _stage_color("pedestal", Color(0, 0, 0))
	var expected_floor := _stage_color("floor", Color(0, 0, 0))
	var expected_bg := _stage_color("background", Color(0, 0, 0))
	var env := $WorldEnvironment.environment as Environment
	if env == null:
		return false
	return pedestal.albedo_color.is_equal_approx(expected_pedestal) and floor_mat.albedo_color.is_equal_approx(expected_floor) and env.background_color.is_equal_approx(expected_bg) and expected_pedestal.r > 0.2

func _load_stage() -> Dictionary:
	var path := ProjectSettings.globalize_path(stage_config)
	var text := FileAccess.get_file_as_string(path)
	var values := {}
	for line in text.split("\n"):
		var trimmed := line.strip_edges()
		if trimmed == "" or trimmed.begins_with("#") or not trimmed.contains(":"):
			continue
		var key := trimmed.get_slice(":", 0).strip_edges()
		var value := trimmed.substr(trimmed.find(":") + 1).strip_edges()
		if value.begins_with("\"") and value.ends_with("\"") and value.length() >= 2:
			value = value.substr(1, value.length() - 2)
		values[key] = value
	return values

func _stage_color(key: String, fallback: Color) -> Color:
	return load("res://yaml_color.gd").parse(stage.get(key, ""), fallback)

func _figure_actor() -> Dictionary:
	var class_info: Dictionary = creator.get_class(str(draft.get("class", "fighter")))
	var race: Dictionary = creator.get_race(str(draft.get("race", "human")))
	var class_model := str(class_info.get("model", ""))
	var race_model := str(race.get("model", ""))
	var model := ""
	if class_model != "" and _model_available(class_model):
		model = class_model
	elif race_model != "" and _model_available(race_model):
		model = race_model
	var tint := str(race.get("model_tint", ""))
	if tint == "":
		tint = str(class_info.get("model_tint", ""))
	var preview_scale := float(stage.get("preview_scale", 1.72))
	return {
		"model": model,
		"model_scale": float(race.get("model_scale", 1.0)) * preview_scale,
		"model_width": float(race.get("model_width", 1.0)),
		"model_tint": tint,
		"model_keep": class_info.get("model_keep", []),
		"side": "party",
		"name": str(draft.get("name", "")),
		"hp": 1,
		"max_hp": 1,
	}

func _rebuild_figure() -> void:
	if figure == null or creator == null:
		return
	var actor := _figure_actor()
	var model := str(actor.get("model", ""))
	if model != "":
		if figure.get_script() == null:
			for child in figure.get_children():
				child.queue_free()
			figure.set_script(load("res://unit_figure.gd"))
			figure.setup("preview", "party", actor)
		else:
			figure.apply_state(actor, false)
		if figure.label:
			figure.label.visible = false
		if figure.hp_bar:
			figure.hp_bar.visible = false
		if figure.hp_fill:
			figure.hp_fill.visible = false
		if figure.nameplate != null:
			figure.nameplate.visible = false
		if figure.ring:
			figure.ring.visible = false
		return
	for child in figure.get_children():
		child.queue_free()
	var class_id := str(draft.get("class", "fighter"))
	var scale_y := float(actor.get("model_scale", 1.0))
	if scale_y <= 0.0:
		scale_y = 1.0
	var height := 1.7 * scale_y / 0.5 if scale_y < 0.99 else 1.7
	var width := float(actor.get("model_width", 1.0))
	var body_mesh := MeshInstance3D.new()
	var capsule := CapsuleMesh.new()
	capsule.radius = 0.28 * width
	capsule.height = height
	body_mesh.mesh = capsule
	body_mesh.position = Vector3(0, height * 0.5, 0)
	var mat := StandardMaterial3D.new()
	var tint := str(actor.get("model_tint", ""))
	mat.albedo_color = load("res://yaml_color.gd").parse(tint, _class_color(class_id)) if tint != "" else _class_color(class_id)
	body_mesh.material_override = mat
	figure.add_child(body_mesh)
	var head := MeshInstance3D.new()
	var sphere := SphereMesh.new()
	sphere.radius = 0.18 * width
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

func _show_step() -> void:
	if steps.is_empty():
		return
	for child in shell.step_host.get_children():
		shell.step_host.remove_child(child)
		child.free()
	var entry: Dictionary = steps[step]
	var packed: PackedScene = load(str(entry.get("scene", "")))
	current_step = packed.instantiate()
	shell.step_host.add_child(current_step)
	if current_step.has_method("bind"):
		current_step.bind(self)
	shell.step_label.text = "Step %d / %d  ·  %s" % [step + 1, steps.size(), entry.get("title", "")]
	shell.back_button.disabled = step == 0
	shell.next_button.text = tr("Create") if step == steps.size() - 1 else "Next"
	_rebuild_figure()
	_refresh_detail()
	_fit_panels()
	step_changed.emit(str(entry.get("id", "")), step)

func _fit_panels() -> void:
	call_deferred("_fit_panels_now")

func _fit_panels_now() -> void:
	var left: Control = shell.get_node("LeftPanel")
	var left_min := left.get_combined_minimum_size()
	left.size = Vector2(max(left_min.x, 336.0), left_min.y)
	var detail_panel: Control = shell.get_node("DetailPanel")
	var detail_min := detail_panel.get_combined_minimum_size()
	detail_panel.size = Vector2(max(detail_min.x, 336.0), detail_min.y)
	detail_panel.position.x = shell.size.x - detail_panel.size.x - 24.0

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
	for key in ["str", "dex", "con", "int", "wis", "cha"]:
		text += "%s %s\n" % [key.to_upper(), abilities.get(key, 10)]
	text += "\nSkills: %s\n" % readable_skills(draft.get("skills", []))
	var spell_max := prepared_spell_max()
	if spell_max > 0:
		text += "Spells: %s / %s\n" % [draft.get("spells", []).size(), spell_max]
	if sheet.has("max_hp"):
		text += "\nHP %s  AC %s  PB +%s\nLevel %s" % [
			sheet.get("max_hp", ""), sheet.get("armor_class", ""),
			sheet.get("proficiency_bonus", ""), sheet.get("level", 1)
		]
	shell.detail.text = text

func _back() -> void:
	step = max(step - 1, 0)
	_show_step()

func _next() -> void:
	if step < steps.size() - 1:
		step += 1
		_show_step()
		return
	refresh_defaults(false)
	_create_character()

func _create_character() -> void:
	var built: Dictionary = creator.build_character(draft)
	if not built.get("ok", false):
		shell.error_label.text = str(built.get("error", "invalid character"))
		return
	sheet = built.get("sheet", built)
	shell.error_label.text = "Created %s" % sheet.get("name", "")
	_refresh_detail()
	character_created.emit(sheet)
	print("HEXCORE_CHARACTER_CREATED")
	if coop_mode:
		submitted.emit(creator.draft_to_json(draft))

func save_sheet() -> void:
	var character_name := str(draft.get("name", "")).strip_edges()
	if character_name == "":
		shell.error_label.text = tr("Name is required to save a character")
		print("HEXCORE_SAVE_BLOCKED_EMPTY_NAME")
		return
	if sheet.is_empty() or str(sheet.get("name", "")).strip_edges() != character_name:
		_create_character()
	if sheet.is_empty():
		shell.error_label.text = tr("Create the character before saving")
		return
	var path := "user://%s.json" % character_name
	var saved: Dictionary = creator.save_sheet(sheet, path)
	if not saved.get("ok", false):
		shell.error_label.text = "Save failed: %s" % saved.get("error", "unknown")
		return
	var resolved := str(saved.get("resolved", saved.get("path", path)))
	shell.error_label.text = "Saved %s" % resolved
	print("HEXCORE_SAVE_OK ", resolved)

func load_sheet() -> void:
	var path := "user://%s.json" % str(draft.get("name", "character"))
	var loaded: Dictionary = creator.load_sheet(path)
	if loaded.get("ok", false):
		sheet = loaded
		shell.error_label.text = "Loaded %s" % loaded.get("name", "")
		_refresh_detail()

func open_level_up() -> void:
	if sheet.is_empty():
		_create_character()
	if sheet.is_empty():
		return
	level_up_started.emit(sheet)
	for child in shell.level_host.get_children():
		child.queue_free()
	var packed: PackedScene = load("res://ui/level_up.tscn")
	level_view = packed.instantiate()
	shell.level_host.add_child(level_view)
	level_view.bind(self)
	level_view.closed.connect(_close_level_up)
	level_view.confirmed.connect(_confirm_level_up)

func _close_level_up() -> void:
	if level_view != null:
		level_view.queue_free()
		level_view = null

func _confirm_level_up(choice: Dictionary) -> void:
	var next := int(sheet.get("level", 1)) + 1
	var awarded: Dictionary = creator.award_xp(sheet, creator.xp_for_level(next) - int(sheet.get("xp", 0)))
	if not awarded.get("ok", false):
		shell.error_label.text = str(awarded.get("error", "xp failed"))
		return
	sheet = awarded.get("sheet", awarded)
	var leveled: Dictionary = creator.apply_level_up(sheet, choice)
	if not leveled.get("ok", false):
		if level_view != null:
			level_view.error_label.text = str(leveled.get("error", "level up failed"))
		sheet = awarded.get("sheet", sheet)
		return
	sheet = leveled.get("sheet", leveled)
	shell.error_label.text = "Now level %s" % sheet.get("level", 1)
	_refresh_detail()
	level_up_completed.emit(sheet)
	if level_view != null:
		level_view.bind(self)

func _smoke_choice() -> Dictionary:
	var class_id := str(sheet.get("class", "fighter"))
	var next := int(sheet.get("level", 1)) + 1
	var choice := {
		"roll_hp": false,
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

func _run_smoke() -> void:
	apply_class_defaults("fighter")
	draft["race"] = "human"
	draft["class"] = "fighter"
	draft["background"] = "acolyte"
	draft["name"] = "Smoke Fighter"
	refresh_defaults(true)
	_rebuild_figure()
	var preview_clip := ""
	if figure != null and figure.has_method("current_animation_clip"):
		preview_clip = str(figure.current_animation_clip())
	var idle_ok := figure != null and figure.has_method("is_standing_idle_clip") and bool(figure.is_standing_idle_clip(preview_clip))
	if not idle_ok:
		push_error("creation preview clip is not a standing idle: %s" % preview_clip)
		print("HEXCORE_CREATION_SMOKE_FAILED")
		get_tree().quit()
		return
	print("HEXCORE_PREVIEW_IDLE_OK ", preview_clip)
	if not _stage_colors_applied():
		push_error("creation stage colors did not parse")
		print("HEXCORE_CREATION_SMOKE_FAILED")
		get_tree().quit()
		return
	print("HEXCORE_STAGE_COLORS_OK")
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
		_confirm_level_up(_smoke_choice())
		if int(sheet.get("level", 0)) != _i + 2:
			push_error("level up failed at %s: %s" % [_i + 2, shell.error_label.text])
			print("HEXCORE_CREATION_SMOKE_FAILED")
			get_tree().quit()
			return
	var named_path := ProjectSettings.globalize_path("user://smoke_fighter.json")
	if not FileAccess.file_exists(named_path):
		push_error("named save did not write %s" % named_path)
		print("HEXCORE_CREATION_SMOKE_FAILED")
		get_tree().quit()
		return
	print("HEXCORE_SAVE_OK ", named_path)
	sheet = {}
	draft["name"] = ""
	save_sheet()
	if shell.error_label.text.find("Name is required") < 0:
		push_error("empty name save was not blocked: %s" % shell.error_label.text)
		print("HEXCORE_CREATION_SMOKE_FAILED")
		get_tree().quit()
		return
	if FileAccess.file_exists(ProjectSettings.globalize_path("user://character.json")):
		push_error("empty name save wrote user://character.json")
		print("HEXCORE_CREATION_SMOKE_FAILED")
		get_tree().quit()
		return
	print("HEXCORE_SAVE_EMPTY_NAME_OK")
	if not _smoke_default_combos():
		print("HEXCORE_CREATION_SMOKE_FAILED")
		get_tree().quit()
		return
	print("HEXCORE_DEFAULT_COMBOS_OK")
	print("HEXCORE_CREATION_SMOKE_OK")
	get_tree().quit()

func _smoke_default_combos() -> bool:
	var races_list: Array = creator.list_races()
	var classes_list: Array = creator.list_classes()
	var backgrounds_list: Array = creator.list_backgrounds()
	var checked := 0
	for race_item in races_list:
		for class_item in classes_list:
			for background_item in backgrounds_list:
				_reset_draft()
				draft["name"] = "Combo"
				apply_race_defaults(str(race_item.get("id", "")))
				apply_class_defaults(str(class_item.get("id", "")))
				draft["background"] = str(background_item.get("id", ""))
				refresh_defaults(true)
				var built: Dictionary = creator.validate_draft(draft)
				if not built.get("ok", false):
					push_error("default combo failed %s/%s/%s: %s" % [
						race_item.get("id", ""),
						class_item.get("id", ""),
						background_item.get("id", ""),
						str(built.get("errors", built.get("error", ""))),
					])
					return false
				checked += 1
	print("HEXCORE_DEFAULT_COMBOS ", checked)
	return checked > 0

func _model_available(path: String) -> bool:
	if path == "":
		return false
	if ResourceLoader.exists(path):
		return true
	var rest := path.substr(6) if path.begins_with("res://") else path
	var candidates: PackedStringArray = PackedStringArray()
	if path.begins_with("res://"):
		candidates.append(ProjectSettings.globalize_path(path))
	candidates.append(OS.get_executable_path().get_base_dir().path_join(rest))
	candidates.append(ProjectSettings.globalize_path("res://").path_join(rest).simplify_path())
	candidates.append(ProjectSettings.globalize_path("res://").path_join("..").path_join(rest).simplify_path())
	for candidate in candidates:
		if candidate != "" and FileAccess.file_exists(candidate):
			return true
	return false
