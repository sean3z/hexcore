extends Node3D

const FURN := "res://assets/kaykit/furniture/"
const REST := "res://assets/kaykit/restaurant/"
const LIGHT := "res://assets/kaykit/halloween/"
const DUNGEON := "res://assets/kaykit/dungeon/"
const EXTRAS_STAIRS := "res://assets/kaykit/extras/dungeon/stairs_wood.gltf"
const TABLEWARE := 0.34
const CRATE := 0.32

const PROPS := [
	# Bar along the north wall, stools facing the room.
	{"path": FURN + "table_medium_long.glb", "pos": Vector3(12.0, 0.0, 3.2), "yaw": 0.0, "scale": 1.0},
	{"path": FURN + "table_medium_long.glb", "pos": Vector3(18.0, 0.0, 3.2), "yaw": 0.0, "scale": 1.0},
	{"path": FURN + "chair_stool_wood.glb", "pos": Vector3(10.6, 0.0, 5.1), "yaw": 180.0, "scale": 1.0},
	{"path": FURN + "chair_stool_wood.glb", "pos": Vector3(12.4, 0.0, 5.1), "yaw": 180.0, "scale": 1.0},
	{"path": FURN + "chair_stool_wood.glb", "pos": Vector3(14.2, 0.0, 5.1), "yaw": 180.0, "scale": 1.0},
	{"path": FURN + "chair_stool_wood.glb", "pos": Vector3(16.6, 0.0, 5.1), "yaw": 180.0, "scale": 1.0},
	{"path": FURN + "chair_stool_wood.glb", "pos": Vector3(18.4, 0.0, 5.1), "yaw": 180.0, "scale": 1.0},
	{"path": FURN + "chair_stool_wood.glb", "pos": Vector3(20.2, 0.0, 5.1), "yaw": 180.0, "scale": 1.0},
	{"path": REST + "stew_bowl.glb", "pos": Vector3(12.0, 1.02, 3.2), "yaw": 10.0, "scale": TABLEWARE},
	{"path": REST + "plate_small.glb", "pos": Vector3(18.2, 1.02, 3.3), "yaw": 20.0, "scale": TABLEWARE},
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
	{"path": REST + "kitchentable_a.glb", "pos": Vector3(5.6, 0.0, 4.4), "yaw": 90.0, "scale": 0.85},
	{"path": REST + "cuttingboard.glb", "pos": Vector3(5.6, 0.88, 4.4), "yaw": 90.0, "scale": 0.4},
	{"path": REST + "knife.glb", "pos": Vector3(5.8, 0.92, 4.3), "yaw": 70.0, "scale": 0.22},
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
	# Hearth on the south wall, west of the stairs.
	{"path": FURN + "chair_a_wood.glb", "pos": Vector3(8.4, 0.0, 19.4), "yaw": 180.0, "scale": 1.0},
	{"path": REST + "pot_large.glb", "pos": Vector3(8.4, 0.0, 21.4), "yaw": 0.0, "scale": 0.7},
	{"path": REST + "pot_a_stew.glb", "pos": Vector3(9.8, 0.0, 21.6), "yaw": 20.0, "scale": 0.7},
	{"path": REST + "pot_b_stew.glb", "pos": Vector3(7.2, 0.0, 21.5), "yaw": -15.0, "scale": 0.7},
	{"path": REST + "food_stew.glb", "pos": Vector3(8.4, 0.4, 21.4), "yaw": 0.0, "scale": 0.55},
	{"path": LIGHT + "lantern_standing.glb", "pos": Vector3(6.2, 0.0, 21.2), "yaw": 0.0, "scale": 0.5},
	{"path": LIGHT + "lantern_standing.glb", "pos": Vector3(11.2, 0.0, 21.2), "yaw": 0.0, "scale": 0.5},
	{"path": FURN + "pictureframe_large_a.glb", "pos": Vector3(16.0, 2.2, 1.3), "yaw": 0.0, "scale": 1.0},
	{"path": FURN + "pictureframe_medium.glb", "pos": Vector3(8.0, 2.1, 1.3), "yaw": 0.0, "scale": 1.0},
	{"path": FURN + "rug_rectangle_a.glb", "pos": Vector3(15.2, 0.02, 12.4), "yaw": 0.0, "scale": 1.3},
	{"path": DUNGEON + "banner_brown.gltf.glb", "pos": Vector3(2.2, 0.0, 8.0), "yaw": 90.0, "scale": 0.5},
]

const SEATS := [
	{"pos": Vector3(12.4, 0.0, 5.1), "look": Vector3(12.4, 0.0, 3.2)},
	{"pos": Vector3(10.6, 0.0, 5.1), "look": Vector3(12.0, 0.0, 3.2)},
	{"pos": Vector3(14.2, 0.0, 5.1), "look": Vector3(12.0, 0.0, 3.2)},
	{"pos": Vector3(18.4, 0.0, 5.1), "look": Vector3(18.0, 0.0, 3.2)},
	{"pos": Vector3(16.6, 0.0, 5.1), "look": Vector3(18.0, 0.0, 3.2)},
	{"pos": Vector3(20.2, 0.0, 5.1), "look": Vector3(18.0, 0.0, 3.2)},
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
	{"pos": Vector3(8.4, 0.0, 19.4), "look": Vector3(8.4, 0.0, 21.4)},
]

func seat_anchors() -> Array:
	return SEATS

func _ready() -> void:
	var root := Node3D.new()
	root.name = "InnDressing"
	add_child(root)
	for i in PROPS.size():
		_place(root, PROPS[i], i)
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
