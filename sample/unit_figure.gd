extends Node3D

var actor_id := ""
var side := "party"
var body: MeshInstance3D
var head: MeshInstance3D
var ring: MeshInstance3D
var label: Label3D
var hp_bar: MeshInstance3D
var hp_fill: MeshInstance3D
var dying := false
var model_root: Node3D
var anim: AnimationPlayer
var current_clip := ""
var loaded_model := ""
var held_main_model := ""
var held_off_model := ""
var rest_pose := "idle"
var fallback_sit := false
var moving := false
var move_running := false
var nameplate: Node3D
var palette: Dictionary = {}

func setup(id: String, unit_side: String, actor: Dictionary = {}) -> void:
	actor_id = id
	side = unit_side
	var palette_path := "res://ui/hud_palette.yaml"
	var cfg := ConfigFile.new()
	if cfg.load("user://hexcore_settings.cfg") == OK and bool(cfg.get_value("settings", "colorblind", false)):
		palette_path = "res://ui/hud_palette_colorblind.yaml"
	palette = load("res://ui/yaml_config.gd").load_map(palette_path)
	ring = _mesh_instance(_torus(0.42, 0.52), _pal("ring"))
	ring.position = Vector3(0.0, 0.04, 0.0)
	ring.visible = false
	add_child(ring)
	_add_contact_shadow()
	_add_rim_light()
	var packed: PackedScene = load("res://ui/hud/nameplate.tscn")
	nameplate = packed.instantiate()
	add_child(nameplate)
	label = nameplate.get_node("Caption")
	hp_bar = nameplate.get_node("HpBar")
	hp_fill = nameplate.get_node("HpFill")
	if nameplate.has_method("apply_colors"):
		nameplate.apply_colors(_pal("nameplate"), _pal("hp_bar"), _pal("hp_fill"))
	var picker := StaticBody3D.new()
	picker.collision_layer = 2
	picker.collision_mask = 0
	var shape := CollisionShape3D.new()
	var capsule := CapsuleShape3D.new()
	capsule.radius = 0.38
	capsule.height = 1.5
	shape.shape = capsule
	shape.position = Vector3(0.0, 0.8, 0.0)
	picker.add_child(shape)
	picker.set_meta("actor_id", id)
	add_child(picker)
	_ensure_model(actor)

var _applied_key := ""
var _cached_aabb := AABB()
var _aabb_valid := false

func apply_state(actor: Dictionary, active: bool) -> void:
	var key := "|".join([
		str(actor.get("model", "")),
		str(actor.get("model_scale", 1.0)),
		str(actor.get("model_width", 1.0)),
		str(actor.get("model_tint", "")),
		str(actor.get("hp", 0)),
		str(actor.get("max_hp", 1)),
		str(actor.get("temp_hp", 0)),
		str(actor.get("pose", "idle")),
		str(actor.get("held_main_model", "")),
		str(actor.get("held_off_model", "")),
		str(actor.get("visible", true)),
		str(actor.get("name", "")),
		str(actor.get("concentrating", "")),
		str(actor.get("nameplate_name", true)),
		str(actor.get("death_successes", 0)),
		str(actor.get("death_failures", 0)),
		str(active),
	])
	if key == _applied_key and (model_root != null or body != null):
		return
	_applied_key = key
	_aabb_valid = false
	_ensure_model(actor)
	_sync_held_gear(actor)
	var hp := int(actor.get("hp", 0))
	var max_hp: int = max(1, int(actor.get("max_hp", 1)))
	var caption := str(actor.get("name", actor_id))
	var status := ""
	if str(actor.get("concentrating", "")) != "":
		status = "Concentrating"
	elif bool(actor.get("surprised", false)):
		status = "Surprised"
	elif hp <= 0:
		status = "Death saves %d success, %d fail" % [int(actor.get("death_successes", 0)), int(actor.get("death_failures", 0))]
	if str(actor.get("concentrating", "")).find("spirit_guardians") >= 0 and nameplate != null:
		nameplate.position.y = maxf(nameplate.position.y, 2.7)
	if nameplate != null and nameplate.has_method("apply_caption"):
		nameplate.apply_caption(caption)
		if nameplate.has_method("apply_status"):
			nameplate.apply_status(status)
	else:
		label.text = caption if status == "" else caption + "\n" + status
	ring.visible = active and hp > 0
	_set_outline(ring.visible)
	var ratio: float = clamp(float(hp) / float(max_hp), 0.0, 1.0)
	var temp_hp := int(actor.get("temp_hp", 0))
	if nameplate != null and nameplate.has_method("apply_vitals"):
		nameplate.apply_vitals(hp, max_hp, temp_hp)
	elif nameplate != null and nameplate.has_method("apply_hp"):
		nameplate.apply_hp(ratio)
	else:
		hp_fill.scale = Vector3(ratio, 1.0, 1.0)
		hp_fill.position.x = -0.43 * (1.0 - ratio)
	if nameplate != null and nameplate.has_method("set_footprint"):
		nameplate.set_footprint(float(actor.get("model_width", 1.0)))
	var shown := bool(actor.get("visible", true)) or side == "party"
	if nameplate != null:
		if nameplate.has_method("set_shown"):
			nameplate.set_shown(shown)
		elif nameplate.has_method("set_bar_visible"):
			nameplate.set_bar_visible(shown)
			nameplate.visible = shown
		if _hides_town_vitals(actor):
			if nameplate.has_method("set_vitals_visible"):
				nameplate.set_vitals_visible(false)
			if bool(actor.get("ambient", false)) and nameplate.has_method("set_name_visible"):
				nameplate.set_name_visible(shown and bool(actor.get("nameplate_name", false)))
	if hp <= 0 and not dying:
		play_death()
	elif hp > 0:
		dying = false
		# Death fallback tips the figure onto its side. Clear that tilt while alive
		# so a wolf at full HP stays standing in its idle pose.
		rotation_degrees.x = 0.0
		rotation_degrees.z = 0.0
		_set_alpha(1.0)
		if not moving:
			_play_rest_pose(actor)

func set_moving(is_moving: bool, running: bool = false) -> void:
	moving = is_moving
	move_running = running and is_moving
	if dying:
		return
	if moving:
		play_move()
	else:
		play_idle()

func _hides_town_vitals(actor: Dictionary) -> bool:
	var unit_side := str(actor.get("side", side))
	if unit_side == "party" or unit_side == "enemy":
		return false
	if str(actor.get("disposition", "")) == "hostile":
		return false
	return unit_side == "npc" or bool(actor.get("is_npc", false)) or bool(actor.get("ambient", false))

func face_travel(dest: Vector3) -> void:
	var flat := Vector3(dest.x, global_position.y, dest.z)
	if global_position.distance_to(flat) <= 0.02:
		return
	# Godot look_at aims -Z at the target. KayKit and Quaternius walk along +Z.
	look_at(flat, Vector3.UP)
	rotate_y(PI)

func face_yaw(degrees: float) -> void:
	rotation_degrees.y = degrees + 180.0

var _breath := 0.0
var _outline_on := false

func _process(delta: float) -> void:
	if dying or model_root == null or moving:
		return
	if not model_root.has_meta("base_scale_y"):
		model_root.set_meta("base_scale_y", model_root.scale.y)
	_breath += delta
	var lift := 1.0 + 0.018 * sin(_breath * 2.2)
	model_root.scale.y = lift * float(model_root.get_meta("base_scale_y"))

func _add_contact_shadow() -> void:
	var blob := MeshInstance3D.new()
	blob.name = "ContactShadow"
	var mesh := CylinderMesh.new()
	mesh.top_radius = 0.42
	mesh.bottom_radius = 0.42
	mesh.height = 0.02
	blob.mesh = mesh
	var mat := StandardMaterial3D.new()
	mat.albedo_color = Color(0.02, 0.02, 0.02, 0.45)
	mat.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
	mat.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
	blob.material_override = mat
	blob.position = Vector3(0.0, 0.02, 0.0)
	blob.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	add_child(blob)

func _add_rim_light() -> void:
	var rim := OmniLight3D.new()
	rim.name = "RimLight"
	rim.light_color = Color(0.72, 0.82, 1.0)
	rim.light_energy = 0.42
	rim.omni_range = 2.2
	rim.shadow_enabled = false
	rim.position = Vector3(-0.6, 1.6, -0.8)
	add_child(rim)

func _set_outline(enabled: bool) -> void:
	if model_root == null or enabled == _outline_on:
		return
	_outline_on = enabled
	var shader: Shader = load("res://shaders/unit_outline.gdshader")
	_apply_outline(model_root, shader if enabled else null)

func _apply_outline(node: Node, shader: Shader) -> void:
	if node is MeshInstance3D:
		var mesh := node as MeshInstance3D
		if shader == null:
			mesh.material_overlay = null
		else:
			var mat := ShaderMaterial.new()
			mat.shader = shader
			mesh.material_overlay = mat
	for child in node.get_children():
		_apply_outline(child, shader)

func play_idle() -> void:
	if rest_pose == "sit" and _play_clip(["Sit_Chair_Idle", "Sit_Chair_Pose", "Sit_Floor_Idle"], true):
		_clear_fallback_sit()
		return
	if rest_pose == "sit":
		_apply_fallback_sit()
	else:
		_clear_fallback_sit()
	if rest_pose == "cheer" and _play_clip(["Cheer", "Interact"], true):
		return
	if rest_pose == "interact" and _play_clip(["Interact", "Use_Item", "PickUp"], true):
		return
	if _play_clip(["Idle", "Idle_Combat", "Unarmed_Idle", "Idle_A", "2H_Melee_Idle", "Jump_Idle", "Rat_Idle", "Spider_Idle", "Bat_Flying", "Flying", "Slime_Idle", "Interact", "Cheer"], true):
		return
	_pose_non_t()
	if anim != null:
		anim.stop()
		current_clip = ""

func _pose_non_t() -> void:
	var skeleton := _find_skeleton(model_root) if model_root != null else null
	if skeleton == null:
		return
	_pose_sit_bone(skeleton, "upperarm.l", Vector3(0.0, 0.0, 72.0))
	_pose_sit_bone(skeleton, "upperarm.r", Vector3(0.0, 0.0, -72.0))
	_pose_sit_bone(skeleton, "upper_arm.l", Vector3(0.0, 0.0, 72.0))
	_pose_sit_bone(skeleton, "upper_arm.r", Vector3(0.0, 0.0, -72.0))

func _apply_fallback_sit() -> void:
	if model_root == null:
		if body != null:
			body.position.y = 0.42
			body.scale.y = 0.72
		if head != null:
			head.position.y = 1.05
		return
	if not fallback_sit:
		model_root.position.y -= 0.38
		fallback_sit = true
	var skeleton := _find_skeleton(model_root)
	if skeleton == null:
		return
	_pose_sit_bone(skeleton, "upperleg.l", Vector3(-78.0, 0.0, 8.0))
	_pose_sit_bone(skeleton, "upperleg.r", Vector3(-78.0, 0.0, -8.0))
	_pose_sit_bone(skeleton, "lowerleg.l", Vector3(72.0, 0.0, 0.0))
	_pose_sit_bone(skeleton, "lowerleg.r", Vector3(72.0, 0.0, 0.0))
	_pose_sit_bone(skeleton, "spine", Vector3(8.0, 0.0, 0.0))

func _clear_fallback_sit() -> void:
	if not fallback_sit:
		return
	fallback_sit = false
	if model_root != null:
		_ground_model(model_root)
	elif body != null:
		body.position.y = 0.7
		body.scale.y = 1.0
		if head != null:
			head.position.y = 1.42

func _find_skeleton(node: Node) -> Skeleton3D:
	if node is Skeleton3D:
		return node
	for child in node.get_children():
		var found := _find_skeleton(child)
		if found != null:
			return found
	return null

func _pose_sit_bone(skeleton: Skeleton3D, bone_name: String, degrees: Vector3) -> void:
	var idx := skeleton.find_bone(bone_name)
	if idx < 0:
		return
	skeleton.set_bone_pose_rotation(idx, Quaternion.from_euler(Vector3(deg_to_rad(degrees.x), deg_to_rad(degrees.y), deg_to_rad(degrees.z))))

func _is_creature_model(path: String) -> bool:
	var lowered := path.to_lower()
	return lowered.contains("quaternius") or lowered.contains("rat") or lowered.contains("spider") or lowered.contains("wolf") or lowered.contains("bat")

func _has_locomotion_clip() -> bool:
	if anim == null:
		return false
	for clip in anim.get_animation_list():
		var name := str(clip)
		if name.contains("Idle") or name.contains("Walk") or name.contains("Flying") or name.contains("Run"):
			return true
	return false

func _swap_to_clip_fallback(actor: Dictionary) -> void:
	var fallback := "res://assets/kaykit/adventurers/Rogue_Hooded.glb"
	if not ResourceLoader.exists(fallback):
		return
	if model_root != null:
		model_root.queue_free()
		model_root = null
	var packed: PackedScene = load(fallback)
	if packed == null:
		return
	model_root = packed.instantiate()
	add_child(model_root)
	anim = _find_anim(model_root)
	if anim != null and not anim.animation_finished.is_connected(_on_anim_finished):
		anim.animation_finished.connect(_on_anim_finished)
	loaded_model = str(actor.get("model", loaded_model))

func _play_rest_pose(actor: Dictionary) -> void:
	rest_pose = str(actor.get("pose", "idle"))
	if actor.has("facing"):
		face_yaw(float(actor.get("facing", 0)))
	play_idle()

func current_animation_clip() -> String:
	return current_clip

func is_standing_idle_clip(clip_name: String = "") -> bool:
	var name := clip_name if clip_name != "" else current_clip
	var leaf := name.get_file() if name.contains("/") else name
	return leaf == "Idle" or leaf == "Idle_Combat" or leaf == "Unarmed_Idle" or leaf == "Idle_A"

func play_move() -> void:
	if move_running:
		_play_clip(["Running_A", "Running_B", "Walking_A", "Walking_B", "Walking", "Walk", "Rat_Run", "Rat_Walk", "Spider_Walk", "Slime_Walk"], true)
		return
	if _play_clip(["Walking_A", "Walking_B", "Walking_C", "Walking", "Walk", "Running_A", "Rat_Walk", "Spider_Walk", "Rat_Run", "Slime_Walk"], true):
		return
	_pose_non_t()

func play_attack() -> void:
	_play_clip(["1H_Melee_Attack_Chop", "1H_Melee_Attack_Stab", "Unarmed_Melee_Attack_Punch_A"], false)

func play_cast() -> void:
	_play_clip(["Spellcasting", "Spellcast_Shoot", "Spellcast_Raise"], false)

func play_hit() -> void:
	_play_clip(["Hit_A", "Hit_B"], false)

func play_death() -> void:
	dying = true
	ring.visible = false
	if _play_clip(["Death_A", "Death_B", "Death_C_Skeletons", "Lie_Pose", "Lie_Idle"], false):
		return
	var tween := create_tween()
	tween.tween_property(self, "rotation_degrees:z", 82.0, 0.45)
	tween.parallel().tween_method(_set_alpha, 1.0, 0.25, 0.55)

func _ensure_model(actor: Dictionary) -> void:
	var path := str(actor.get("model", ""))
	if path == loaded_model and (model_root != null or body != null):
		_apply_visuals(actor)
		return
	_clear_figure()
	loaded_model = ""
	var resolved := path
	if path != "" and not path.begins_with("res://"):
		var pack = HexcorePack.new()
		resolved = pack.resolve_model(path)
	if resolved != "" and not ResourceLoader.exists(resolved):
		var filesystem := _filesystem_model_path(resolved)
		if filesystem != "":
			resolved = filesystem
	if resolved != "" and resolved.begins_with("res://") and ResourceLoader.exists(resolved):
		var packed: PackedScene = load(resolved)
		if packed != null:
			loaded_model = path
			model_root = packed.instantiate()
			add_child(model_root)
			_hide_unused_gear(model_root, actor.get("model_keep", []))
			anim = _find_anim(model_root)
			if anim != null and not anim.animation_finished.is_connected(_on_anim_finished):
				anim.animation_finished.connect(_on_anim_finished)
			if not _has_locomotion_clip() and not _is_creature_model(resolved):
				_swap_to_clip_fallback(actor)
			_apply_visuals(actor)
			_sync_held_gear(actor)
			play_idle()
			return
	var runtime_path := resolved
	if runtime_path.begins_with("res://"):
		runtime_path = ProjectSettings.globalize_path(runtime_path)
	if runtime_path != "" and (runtime_path.ends_with(".glb") or runtime_path.ends_with(".gltf")) and FileAccess.file_exists(runtime_path):
		var runtime := _load_runtime_gltf(runtime_path)
		if runtime != null:
			loaded_model = path
			model_root = runtime
			add_child(model_root)
			_hide_unused_gear(model_root, actor.get("model_keep", []))
			anim = _find_anim(model_root)
			if anim != null and not anim.animation_finished.is_connected(_on_anim_finished):
				anim.animation_finished.connect(_on_anim_finished)
			if not _has_locomotion_clip() and not _is_creature_model(resolved):
				_swap_to_clip_fallback(actor)
			_apply_visuals(actor)
			_sync_held_gear(actor)
			play_idle()
			return
	_build_capsule(actor)

func _filesystem_model_path(resolved: String) -> String:
	var rest := resolved
	if rest.begins_with("res://"):
		rest = rest.substr(6)
	var candidates: PackedStringArray = PackedStringArray()
	if resolved.begins_with("res://"):
		candidates.append(ProjectSettings.globalize_path(resolved))
	candidates.append(OS.get_executable_path().get_base_dir().path_join(rest))
	candidates.append(ProjectSettings.globalize_path("res://").path_join(rest).simplify_path())
	candidates.append(ProjectSettings.globalize_path("res://").path_join("..").path_join(rest).simplify_path())
	for candidate in candidates:
		if candidate != "" and FileAccess.file_exists(candidate):
			return candidate
	return ""

func loaded_model_path() -> String:
	return loaded_model

func uses_runtime_gltf() -> bool:
	return model_root != null and (loaded_model.ends_with(".glb") or loaded_model.ends_with(".gltf") or loaded_model.contains("/models/"))

func _load_runtime_gltf(path: String) -> Node3D:
	var document := GLTFDocument.new()
	var state := GLTFState.new()
	var err := document.append_from_file(path, state)
	if err != OK:
		return null
	var generated: Node = document.generate_scene(state)
	if generated is Node3D:
		return generated
	if generated != null:
		var wrapper := Node3D.new()
		wrapper.add_child(generated)
		return wrapper
	return null

func _apply_visuals(actor: Dictionary) -> void:
	var scale_y := float(actor.get("model_scale", 1.0))
	if scale_y <= 0.0:
		scale_y = 1.0
	var width := float(actor.get("model_width", 1.0))
	if width <= 0.0:
		width = 1.0
	if model_root != null:
		model_root.scale = Vector3(scale_y * width, scale_y, scale_y * width)
		_tint_model(model_root, str(actor.get("model_tint", "")))
		_ground_model(model_root)
		_place_overlays()
	elif body != null:
		body.scale = Vector3(width, scale_y, width)
		_place_overlays()

func _place_overlays() -> void:
	var height := 1.7
	var local_center := Vector3.ZERO
	if model_root != null:
		var aabb := _world_aabb(model_root)
		if aabb.size.y > 0.05:
			height = aabb.position.y + aabb.size.y - global_position.y
			var world_center := aabb.get_center()
			local_center = to_local(Vector3(world_center.x, global_position.y, world_center.z))
	elif body != null:
		height = body.position.y + 0.7 * body.scale.y
	if nameplate != null:
		nameplate.position = Vector3(local_center.x + nameplate_offset.x, nameplate_offset.y, local_center.z)
	if nameplate != null and nameplate.has_method("place"):
		nameplate.place(height)
	else:
		if label != null:
			label.position = Vector3(0.0, height + 0.28, 0.0)
		if hp_bar != null:
			hp_bar.position = Vector3(0.0, height + 0.08, 0.0)
		if hp_fill != null:
			hp_fill.position = Vector3(hp_fill.position.x, height + 0.08, 0.0)

func _build_capsule(actor: Dictionary) -> void:
	var color: Color = _pal("party_fallback") if side == "party" else _pal("enemy_fallback")
	var tint := str(actor.get("model_tint", ""))
	if tint != "":
		color = load("res://yaml_color.gd").parse(tint, color)
	body = _mesh_instance(_capsule(0.32, 1.15), color)
	body.position = Vector3(0.0, 0.7, 0.0)
	add_child(body)
	head = _mesh_instance(_sphere(0.24), color.lightened(0.15))
	head.position = Vector3(0.0, 1.42, 0.0)
	add_child(head)
	_apply_visuals(actor)

func _clear_figure() -> void:
	if model_root != null:
		model_root.queue_free()
		model_root = null
	if body != null:
		body.queue_free()
		body = null
	if head != null:
		head.queue_free()
		head = null
	anim = null
	current_clip = ""
	held_main_model = ""
	held_off_model = ""

func _sync_held_gear(actor: Dictionary) -> void:
	if model_root == null:
		return
	var main_path := str(actor.get("held_main_model", ""))
	var off_path := str(actor.get("held_off_model", ""))
	if main_path == "" and off_path == "":
		_clear_held_gear()
		held_main_model = ""
		held_off_model = ""
		_hide_unused_gear(model_root, actor.get("model_keep", []))
		return
	_hide_all_builtin_gear(model_root)
	if main_path != held_main_model:
		_attach_held(model_root, "handslot.r", "HeldMain", main_path, 1.8)
		held_main_model = main_path
	if off_path != held_off_model:
		_attach_held(model_root, "handslot.l", "HeldOff", off_path, 1.8)
		held_off_model = off_path

func _clear_held_gear() -> void:
	if model_root == null:
		return
	for slot_name in ["handslot.r", "handslot.l"]:
		var slot := _find_named(model_root, slot_name)
		if slot == null:
			continue
		for child_name in ["HeldMain", "HeldOff"]:
			var held := slot.get_node_or_null(child_name)
			if held != null:
				held.queue_free()

func _attach_held(root: Node, slot_name: String, child_name: String, path: String, scale: float) -> void:
	var slot := _find_named(root, slot_name)
	if slot == null:
		return
	var existing := slot.get_node_or_null(child_name)
	if existing != null:
		existing.queue_free()
	if path == "":
		return
	var held := _load_held_model(path)
	if held == null:
		return
	held.name = child_name
	if scale <= 0.0:
		scale = 1.0
	held.scale = Vector3.ONE * scale
	held.rotation_degrees = Vector3(0.0, 0.0, 0.0)
	slot.add_child(held)

func _load_held_model(path: String) -> Node3D:
	var resolved := path
	if path != "" and not path.begins_with("res://"):
		var pack = HexcorePack.new()
		resolved = pack.resolve_model(path)
	if resolved.begins_with("res://") and ResourceLoader.exists(resolved):
		var packed: PackedScene = load(resolved)
		if packed != null:
			var inst := packed.instantiate()
			if inst is Node3D:
				return inst
			var wrap := Node3D.new()
			wrap.add_child(inst)
			return wrap
	var fs := _filesystem_model_path(resolved)
	if fs == "":
		fs = resolved
		if fs.begins_with("res://"):
			fs = ProjectSettings.globalize_path(fs)
	if fs != "" and FileAccess.file_exists(fs):
		return _load_runtime_gltf(fs)
	return null

func _hide_all_builtin_gear(node: Node) -> void:
	var parent_name := str(node.get_parent().name) if node.get_parent() != null else ""
	if parent_name.begins_with("handslot") and str(node.name) != "HeldMain" and str(node.name) != "HeldOff":
		node.visible = false
	for child in node.get_children():
		_hide_all_builtin_gear(child)

func _find_named(node: Node, want: String) -> Node:
	if str(node.name) == want:
		return node
	for child in node.get_children():
		var found := _find_named(child, want)
		if found != null:
			return found
	return null

func _hide_unused_gear(node: Node, keep_value: Variant) -> void:
	var keep: Array = []
	if typeof(keep_value) == TYPE_ARRAY:
		keep = keep_value
	elif typeof(keep_value) == TYPE_PACKED_STRING_ARRAY:
		for item in keep_value:
			keep.append(item)
	_hide_gear_recursive(node, keep)

func _hide_gear_recursive(node: Node, keep: Array) -> void:
	var parent_name := str(node.get_parent().name) if node.get_parent() != null else ""
	if parent_name.begins_with("handslot"):
		node.visible = keep.is_empty() or keep.has(str(node.name))
	for child in node.get_children():
		_hide_gear_recursive(child, keep)

func _ground_model(node: Node3D) -> void:
	var aabb := _world_aabb(node)
	if aabb.size.y <= 0.001:
		return
	node.position.y -= aabb.position.y

var nameplate_offset := Vector3.ZERO

func set_nameplate_offset(offset: Vector3) -> void:
	var next := Vector3(offset.x, offset.y, 0.0)
	if next.is_equal_approx(nameplate_offset):
		return
	nameplate_offset = next
	if nameplate != null:
		nameplate.position = Vector3(nameplate_offset.x, nameplate_offset.y, nameplate.position.z)

func label_anchor() -> Vector3:
	var aabb := unit_aabb()
	return Vector3(aabb.get_center().x, aabb.position.y + aabb.size.y, aabb.get_center().z)

func nameplate_anchor() -> Vector3:
	if nameplate != null:
		var caption_node: Node = nameplate.get_node_or_null("Caption")
		if caption_node is Node3D:
			return (caption_node as Node3D).global_position
		return nameplate.global_position
	return label_anchor()

func invalidate_aabb() -> void:
	_aabb_valid = false

func unit_aabb() -> AABB:
	if _aabb_valid:
		return _cached_aabb
	if model_root != null:
		var aabb := _world_aabb(model_root)
		if aabb.size.y > 0.05:
			_cached_aabb = aabb
			_aabb_valid = true
			return aabb
	var height := 1.7
	if body != null:
		height = maxf(1.5, body.position.y + 0.7 * body.scale.y)
	return AABB(global_position + Vector3(-0.4, 0.0, -0.4), Vector3(0.8, height, 0.8))

func _world_aabb(node: Node) -> AABB:
	var boxes: Array[AABB] = []
	_collect_aabb(node, boxes)
	if boxes.is_empty():
		return AABB()
	var merged := boxes[0]
	for i in range(1, boxes.size()):
		merged = merged.merge(boxes[i])
	return merged

func _collect_aabb(node: Node, boxes: Array[AABB]) -> void:
	if node is MeshInstance3D:
		var mesh := node as MeshInstance3D
		if mesh.visible and mesh.mesh != null:
			boxes.append(mesh.global_transform * mesh.get_aabb())
	for child in node.get_children():
		_collect_aabb(child, boxes)

func _tint_model(node: Node, tint: String) -> void:
	if tint == "":
		return
	var color: Color = load("res://yaml_color.gd").parse(tint, _pal("nameplate"))
	_tint_recursive(node, color)

func _tint_recursive(node: Node, color: Color) -> void:
	if node is MeshInstance3D:
		var mesh := node as MeshInstance3D
		var mat := mesh.material_override as BaseMaterial3D
		if mat == null:
			var base := mesh.get_active_material(0)
			if base is BaseMaterial3D:
				mat = (base as BaseMaterial3D).duplicate()
			else:
				mat = StandardMaterial3D.new()
			mesh.material_override = mat
		var tinted := color
		tinted.a = mat.albedo_color.a
		mat.albedo_color = tinted
	for child in node.get_children():
		_tint_recursive(child, color)

func _find_anim(node: Node) -> AnimationPlayer:
	if node is AnimationPlayer:
		return node
	for child in node.get_children():
		var found := _find_anim(child)
		if found != null:
			return found
	return null

func _play_clip(candidates: Array, loop: bool) -> bool:
	if anim == null:
		return false
	var names := anim.get_animation_list()
	for candidate in candidates:
		for clip in names:
			var clip_name := str(clip)
			if clip_name == str(candidate) or clip_name.ends_with("/" + str(candidate)) or clip_name.ends_with("|" + str(candidate)):
				if current_clip == clip_name and anim.is_playing() and loop:
					return true
				var animation := anim.get_animation(clip_name)
				if animation != null:
					animation.loop_mode = Animation.LOOP_LINEAR if loop else Animation.LOOP_NONE
				anim.play(clip_name)
				current_clip = clip_name
				return true
	return false

func _on_anim_finished(_name: StringName) -> void:
	if dying:
		return
	if moving:
		play_move()
	else:
		play_idle()

func _set_alpha(alpha: float) -> void:
	for mesh in [body, head]:
		if mesh == null:
			continue
		var mat := mesh.material_override as StandardMaterial3D
		if mat:
			mat.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
			mat.albedo_color.a = alpha

func _pal(key: String) -> Color:
	var parser = load("res://yaml_color.gd")
	return parser.parse(palette.get(key, "#ffffff"), parser.parse("#ffffff", Color.WHITE))

func _mesh_instance(mesh: Mesh, color: Color) -> MeshInstance3D:
	var node := MeshInstance3D.new()
	node.mesh = mesh
	var mat := StandardMaterial3D.new()
	mat.albedo_color = color
	mat.roughness = 0.72
	node.material_override = mat
	node.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_ON
	return node

func _capsule(radius: float, height: float) -> CapsuleMesh:
	var mesh := CapsuleMesh.new()
	mesh.radius = radius
	mesh.height = height
	return mesh

func _sphere(radius: float) -> SphereMesh:
	var mesh := SphereMesh.new()
	mesh.radius = radius
	mesh.height = radius * 2.0
	return mesh

func _torus(inner: float, outer: float) -> TorusMesh:
	var mesh := TorusMesh.new()
	mesh.inner_radius = inner
	mesh.outer_radius = outer
	return mesh

func _box(size: Vector3) -> BoxMesh:
	var mesh := BoxMesh.new()
	mesh.size = size
	return mesh
