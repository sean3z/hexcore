extends Node3D

const FURN := "res://assets/kaykit/furniture/"
const REST := "res://assets/kaykit/restaurant/"
const LIGHT := "res://assets/kaykit/halloween/"
const DUNGEON := "res://assets/kaykit/dungeon/"
const EXTRAS_STAIRS := "res://assets/kaykit/extras/dungeon/stairs_wood.gltf"
const TABLEWARE := 0.34
const CRATE := 0.32

const PROPS := [
	# Bar stools face the north-wall counter built in _build_bar_counter.
	{"path": FURN + "chair_stool_wood.glb", "pos": Vector3(10.6, 0.0, 4.35), "yaw": 180.0, "scale": 1.0},
	{"path": FURN + "chair_stool_wood.glb", "pos": Vector3(12.4, 0.0, 4.35), "yaw": 180.0, "scale": 1.0},
	{"path": FURN + "chair_stool_wood.glb", "pos": Vector3(14.2, 0.0, 4.35), "yaw": 180.0, "scale": 1.0},
	{"path": FURN + "chair_stool_wood.glb", "pos": Vector3(16.6, 0.0, 4.35), "yaw": 180.0, "scale": 1.0},
	{"path": FURN + "chair_stool_wood.glb", "pos": Vector3(18.4, 0.0, 4.35), "yaw": 180.0, "scale": 1.0},
	{"path": FURN + "chair_stool_wood.glb", "pos": Vector3(20.2, 0.0, 4.35), "yaw": 180.0, "scale": 1.0},
	{"path": REST + "stew_bowl.glb", "pos": Vector3(12.0, 0.94, 2.55), "yaw": 10.0, "scale": TABLEWARE},
	{"path": REST + "plate_small.glb", "pos": Vector3(18.2, 0.94, 2.65), "yaw": 20.0, "scale": TABLEWARE},
	{"path": FURN + "shelf_a_big.glb", "pos": Vector3(12.0, 0.0, 1.3), "yaw": 0.0, "scale": 1.0},
	{"path": FURN + "shelf_b_large.glb", "pos": Vector3(18.0, 0.0, 1.3), "yaw": 0.0, "scale": 1.0},
	{"path": FURN + "cabinet_medium.glb", "pos": Vector3(24.4, 0.0, 1.6), "yaw": 0.0, "scale": 1.0},
	{"path": REST + "jar_a_medium.glb", "pos": Vector3(11.4, 0.42, 1.3), "yaw": 0.0, "scale": 0.7},
	{"path": REST + "jar_b_small.glb", "pos": Vector3(12.4, 0.42, 1.3), "yaw": 15.0, "scale": 0.7},
	{"path": FURN + "book_set.glb", "pos": Vector3(18.0, 0.42, 1.3), "yaw": 0.0, "scale": 0.8},
	{"path": "res://assets/kaykit/medieval/barrel.glb", "pos": Vector3(26.6, 0.0, 2.2), "yaw": 10.0, "scale": 2.4},
	{"path": "res://assets/kaykit/medieval/barrel.glb", "pos": Vector3(27.6, 0.0, 3.4), "yaw": -8.0, "scale": 2.4},
	# Small kitchen crates tucked beside the bar, not in the walking lane.
	{"path": REST + "crate_cheese.glb", "pos": Vector3(5.4, 0.0, 2.0), "yaw": 8.0, "scale": CRATE},
	{"path": REST + "crate_ham.glb", "pos": Vector3(6.3, 0.0, 2.1), "yaw": -12.0, "scale": CRATE},
	{"path": REST + "crate_carrots.glb", "pos": Vector3(5.5, 0.0, 2.9), "yaw": 20.0, "scale": CRATE},
	{"path": REST + "kitchentable_a.glb", "pos": Vector3(3.2, 0.0, 6.2), "yaw": 90.0, "scale": 0.85},
	{"path": REST + "cuttingboard.glb", "pos": Vector3(3.2, 0.88, 6.2), "yaw": 90.0, "scale": 0.4},
	{"path": REST + "knife.glb", "pos": Vector3(3.4, 0.92, 6.1), "yaw": 70.0, "scale": 0.22},
	# Dining tables with chairs and a clear aisle from the west door.
	{"path": FURN + "table_medium.glb", "pos": Vector3(10.0, 0.0, 12.0), "yaw": 0.0, "scale": 1.0},
	{"path": FURN + "chair_a_wood.glb", "pos": Vector3(10.0, 0.0, 10.6), "yaw": 180.0, "scale": 1.0},
	{"path": FURN + "chair_b_wood.glb", "pos": Vector3(10.0, 0.0, 13.4), "yaw": 0.0, "scale": 1.0},
	{"path": FURN + "chair_a_wood.glb", "pos": Vector3(8.6, 0.0, 12.0), "yaw": 90.0, "scale": 1.0},
	{"path": FURN + "chair_b_wood.glb", "pos": Vector3(11.4, 0.0, 12.0), "yaw": -90.0, "scale": 1.0},
	{"path": REST + "plate.glb", "pos": Vector3(9.6, 1.02, 12.0), "yaw": 0.0, "scale": TABLEWARE},
	{"path": REST + "stew_bowl.glb", "pos": Vector3(10.4, 1.02, 12.1), "yaw": 25.0, "scale": TABLEWARE},
	{"path": LIGHT + "candle_triple.glb", "pos": Vector3(10.0, 1.02, 11.6), "yaw": 0.0, "scale": 0.45},
	{"path": FURN + "table_medium.glb", "pos": Vector3(20.5, 0.0, 12.2), "yaw": 0.0, "scale": 1.0},
	{"path": FURN + "chair_a_wood.glb", "pos": Vector3(20.5, 0.0, 10.8), "yaw": 180.0, "scale": 1.0},
	{"path": FURN + "chair_b_wood.glb", "pos": Vector3(20.5, 0.0, 13.6), "yaw": 0.0, "scale": 1.0},
	{"path": FURN + "chair_a_wood.glb", "pos": Vector3(19.1, 0.0, 12.2), "yaw": 90.0, "scale": 1.0},
	{"path": FURN + "chair_b_wood.glb", "pos": Vector3(21.9, 0.0, 12.2), "yaw": -90.0, "scale": 1.0},
	{"path": REST + "food_dinner.glb", "pos": Vector3(20.3, 1.02, 12.2), "yaw": 12.0, "scale": TABLEWARE},
	{"path": REST + "bowl.glb", "pos": Vector3(20.9, 1.02, 12.0), "yaw": 0.0, "scale": TABLEWARE},
	{"path": LIGHT + "candle_triple.glb", "pos": Vector3(20.5, 1.02, 11.8), "yaw": 18.0, "scale": 0.45},
	{"path": FURN + "table_small.glb", "pos": Vector3(14.8, 0.0, 15.6), "yaw": 0.0, "scale": 1.0},
	{"path": FURN + "chair_stool_wood.glb", "pos": Vector3(14.0, 0.0, 15.6), "yaw": 90.0, "scale": 1.0},
	{"path": FURN + "chair_stool_wood.glb", "pos": Vector3(15.6, 0.0, 15.6), "yaw": -90.0, "scale": 1.0},
	{"path": REST + "plate_small.glb", "pos": Vector3(14.8, 1.02, 15.6), "yaw": 0.0, "scale": TABLEWARE},
	# Hearth chair faces the north-wall fireplace built in _build_hearth.
	{"path": FURN + "chair_a_wood.glb", "pos": Vector3(5.2, 0.0, 4.4), "yaw": 180.0, "scale": 1.0},
	{"path": REST + "pot_large.glb", "pos": Vector3(6.6, 0.0, 2.2), "yaw": 0.0, "scale": 0.55},
	{"path": LIGHT + "lantern_standing.glb", "pos": Vector3(3.4, 0.0, 2.4), "yaw": 0.0, "scale": 0.5},
	{"path": FURN + "pictureframe_large_a.glb", "pos": Vector3(16.0, 2.2, 1.3), "yaw": 0.0, "scale": 1.0},
	{"path": FURN + "pictureframe_medium.glb", "pos": Vector3(8.0, 2.1, 1.3), "yaw": 0.0, "scale": 1.0},
	{"path": FURN + "rug_rectangle_a.glb", "pos": Vector3(15.2, 0.02, 12.4), "yaw": 0.0, "scale": 1.3},
	{"path": DUNGEON + "banner_brown.gltf.glb", "pos": Vector3(2.2, 0.0, 8.0), "yaw": 90.0, "scale": 0.5},
]

const SEATS := [
	{"pos": Vector3(12.4, 0.0, 4.35), "look": Vector3(12.4, 0.0, 2.5)},
	{"pos": Vector3(10.6, 0.0, 4.35), "look": Vector3(12.0, 0.0, 2.5)},
	{"pos": Vector3(14.2, 0.0, 4.35), "look": Vector3(12.0, 0.0, 2.5)},
	{"pos": Vector3(18.4, 0.0, 4.35), "look": Vector3(18.0, 0.0, 2.5)},
	{"pos": Vector3(16.6, 0.0, 4.35), "look": Vector3(18.0, 0.0, 2.5)},
	{"pos": Vector3(20.2, 0.0, 4.35), "look": Vector3(18.0, 0.0, 2.5)},
	{"pos": Vector3(10.0, 0.0, 13.4), "look": Vector3(10.0, 0.0, 12.0)},
	{"pos": Vector3(10.0, 0.0, 10.6), "look": Vector3(10.0, 0.0, 12.0)},
	{"pos": Vector3(8.6, 0.0, 12.0), "look": Vector3(10.0, 0.0, 12.0)},
	{"pos": Vector3(11.4, 0.0, 12.0), "look": Vector3(10.0, 0.0, 12.0)},
	{"pos": Vector3(20.5, 0.0, 13.6), "look": Vector3(20.5, 0.0, 12.2)},
	{"pos": Vector3(20.5, 0.0, 10.8), "look": Vector3(20.5, 0.0, 12.2)},
	{"pos": Vector3(19.1, 0.0, 12.2), "look": Vector3(20.5, 0.0, 12.2)},
	{"pos": Vector3(21.9, 0.0, 12.2), "look": Vector3(20.5, 0.0, 12.2)},
	{"pos": Vector3(14.0, 0.0, 15.6), "look": Vector3(14.8, 0.0, 15.6)},
	{"pos": Vector3(15.6, 0.0, 15.6), "look": Vector3(14.8, 0.0, 15.6)},
	{"pos": Vector3(5.2, 0.0, 4.4), "look": Vector3(5.2, 0.0, 1.6)},
]

func seat_anchors() -> Array:
	return SEATS

func _ready() -> void:
	var root := Node3D.new()
	root.name = "InnDressing"
	add_child(root)
	for i in PROPS.size():
		_place(root, PROPS[i], i)
	_build_bar_counter(root)
	_build_hearth(root)
	_place_stairs(root)
	_apply_fallback(self)

func _place(parent: Node3D, prop: Dictionary, index: int) -> void:
	var node := _instance_model(str(prop.get("path", "")))
	if node == null:
		return
	node.name = "InnProp_%d" % index
	node.position = prop.get("pos", Vector3.ZERO)
	node.rotation_degrees.y = float(prop.get("yaw", 0.0))
	var scale := float(prop.get("scale", 1.0))
	node.scale = Vector3.ONE * scale
	parent.add_child(node)
	if str(prop.get("path", "")).contains("rug_"):
		_dress_rug(node)

func _dress_rug(node: Node) -> void:
	# KayKit rug UVs sample the furniture atlas orange swatch, which reads as a
	# flat yellow plane. Paint a proper woven rug instead.
	var mat := StandardMaterial3D.new()
	mat.albedo_color = Color(0.46, 0.16, 0.14)
	mat.roughness = 0.92
	_paint_meshes(node, mat)

func _paint_meshes(node: Node, mat: Material) -> void:
	if node is MeshInstance3D:
		(node as MeshInstance3D).material_override = mat
	for child in node.get_children():
		_paint_meshes(child, mat)

func _wood_mat(color: Color) -> StandardMaterial3D:
	var mat := StandardMaterial3D.new()
	mat.albedo_color = color
	mat.roughness = 0.86
	return mat

func _box_mesh(parent: Node3D, size: Vector3, pos: Vector3, mat: StandardMaterial3D) -> MeshInstance3D:
	var node := MeshInstance3D.new()
	var mesh := BoxMesh.new()
	mesh.size = size
	node.mesh = mesh
	node.material_override = mat
	node.position = pos
	parent.add_child(node)
	return node

func _build_bar_counter(parent: Node3D) -> void:
	var extras := "res://assets/kaykit/extras/dungeon/bar_straight_A.gltf"
	var bar := Node3D.new()
	bar.name = "InnBarCounter"
	bar.position = Vector3(15.4, 0.0, 2.45)
	bar.set_meta("prop_base", "dungeon_bar")
	parent.add_child(bar)
	if _asset_exists(extras):
		for i in 3:
			var piece := _instance_model(extras)
			if piece == null:
				break
			piece.position = Vector3(-4.0 + float(i) * 4.0, 0.0, 0.0)
			piece.scale = Vector3.ONE * 1.15
			bar.add_child(piece)
		if bar.get_child_count() > 0:
			return
	var wood := _wood_mat(Color(0.38, 0.22, 0.12))
	var top := _wood_mat(Color(0.48, 0.30, 0.16))
	_box_mesh(bar, Vector3(12.4, 0.82, 1.15), Vector3(0.0, 0.41, 0.0), wood)
	_box_mesh(bar, Vector3(12.7, 0.10, 1.35), Vector3(0.0, 0.86, 0.02), top)
	_box_mesh(bar, Vector3(12.4, 0.10, 0.16), Vector3(0.0, 0.18, 0.62), wood)

func _build_hearth(parent: Node3D) -> void:
	var hearth := Node3D.new()
	hearth.name = "InnHearth"
	hearth.position = Vector3(5.2, 0.0, 1.35)
	hearth.rotation_degrees.y = -90.0
	parent.add_child(hearth)
	var stone := _wood_mat(Color(0.38, 0.36, 0.34))
	stone.roughness = 0.95
	var dark := _wood_mat(Color(0.08, 0.07, 0.06))
	_box_mesh(hearth, Vector3(1.5, 2.4, 2.8), Vector3(0.0, 1.2, 0.0), stone)
	_box_mesh(hearth, Vector3(0.7, 1.15, 1.5), Vector3(0.42, 0.72, 0.0), dark)
	_box_mesh(hearth, Vector3(1.7, 0.18, 3.0), Vector3(0.05, 0.09, 0.0), stone)
	_box_mesh(hearth, Vector3(1.8, 0.22, 3.1), Vector3(0.0, 2.45, 0.0), stone)
	var fire := MeshInstance3D.new()
	var flame := SphereMesh.new()
	flame.radius = 0.28
	flame.height = 0.7
	fire.mesh = flame
	var fire_mat := StandardMaterial3D.new()
	fire_mat.albedo_color = Color(1.0, 0.42, 0.12)
	fire_mat.emission_enabled = true
	fire_mat.emission = Color(1.0, 0.38, 0.08)
	fire_mat.emission_energy_multiplier = 3.4
	fire.material_override = fire_mat
	fire.position = Vector3(0.38, 0.55, 0.0)
	hearth.add_child(fire)
	var ember := fire.duplicate()
	ember.scale = Vector3(0.7, 1.15, 0.7)
	ember.position = Vector3(0.34, 0.82, 0.12)
	hearth.add_child(ember)
	var light := OmniLight3D.new()
	light.light_color = Color(1.0, 0.55, 0.22)
	light.light_energy = 2.8
	light.omni_range = 7.5
	light.shadow_enabled = false
	light.position = Vector3(0.7, 1.1, 0.0)
	hearth.add_child(light)
	var torch := _instance_model(DUNGEON + "torch_lit.gltf.glb")
	if torch != null:
		torch.position = Vector3(0.55, 1.15, 0.0)
		torch.scale = Vector3.ONE * 0.55
		hearth.add_child(torch)

func _place_stairs(parent: Node3D) -> void:
	var stairs := Node3D.new()
	stairs.name = "InnStairs"
	stairs.position = Vector3(17.0, 0.0, 21.6)
	stairs.set_meta("prop_base", "dungeon_stairs")
	parent.add_child(stairs)
	if _asset_exists(EXTRAS_STAIRS):
		var mesh := _instance_model(EXTRAS_STAIRS)
		if mesh != null:
			mesh.rotation_degrees.y = 180.0
			mesh.scale = Vector3.ONE * 0.55
			stairs.add_child(mesh)
			return
	_build_fallback_stairs(stairs)

func _build_fallback_stairs(parent: Node3D) -> void:
	var wood := StandardMaterial3D.new()
	wood.albedo_color = Color(0.42, 0.28, 0.16)
	wood.roughness = 0.9
	for i in 8:
		var step := MeshInstance3D.new()
		var box := BoxMesh.new()
		box.size = Vector3(2.2, 0.18, 0.42)
		step.mesh = box
		step.material_override = wood
		step.position = Vector3(0.0, 0.09 + float(i) * 0.18, 1.4 - float(i) * 0.38)
		parent.add_child(step)
	var rail := MeshInstance3D.new()
	var rail_mesh := BoxMesh.new()
	rail_mesh.size = Vector3(0.12, 1.1, 3.2)
	rail.mesh = rail_mesh
	rail.material_override = wood
	rail.position = Vector3(-1.15, 0.7, 0.1)
	parent.add_child(rail)
	var rail_r := rail.duplicate()
	rail_r.position.x = 1.15
	parent.add_child(rail_r)

func _apply_fallback(node: Node) -> void:
	var extras := {
		"dungeon_stool": "res://assets/kaykit/extras/dungeon/stool.gltf",
		"dungeon_bar": "res://assets/kaykit/extras/dungeon/bar_straight_A.gltf",
		"dungeon_stairs": EXTRAS_STAIRS,
	}
	var base := str(node.get_meta("prop_base", ""))
	if base != "" and extras.has(base) and _asset_exists(str(extras[base])):
		var packed_path := str(extras[base])
		var replacement := _instance_model(packed_path)
		if replacement != null and node.get_parent() != null:
			replacement.name = node.name
			replacement.transform = node.transform
			replacement.set_meta("prop_base", base)
			var parent := node.get_parent()
			var idx := node.get_index()
			parent.remove_child(node)
			parent.add_child(replacement)
			parent.move_child(replacement, idx)
			node.free()
			node = replacement
	for child in node.get_children():
		_apply_fallback(child)

func _asset_exists(path: String) -> bool:
	if ResourceLoader.exists(path):
		return true
	var fs := ProjectSettings.globalize_path(path) if path.begins_with("res://") else path
	return FileAccess.file_exists(fs)

func _instance_model(path: String) -> Node3D:
	if path == "":
		return null
	if ResourceLoader.exists(path):
		var packed: PackedScene = load(path)
		if packed != null:
			var inst := packed.instantiate()
			if inst is Node3D:
				return inst
			var wrap := Node3D.new()
			wrap.add_child(inst)
			return wrap
	var fs := ProjectSettings.globalize_path(path) if path.begins_with("res://") else path
	if not FileAccess.file_exists(fs):
		return null
	var document := GLTFDocument.new()
	var state := GLTFState.new()
	if document.append_from_file(fs, state) != OK:
		return null
	var generated: Node = document.generate_scene(state)
	if generated is Node3D:
		return generated
	if generated != null:
		var wrapper := Node3D.new()
		wrapper.add_child(generated)
		return wrapper
	return null
