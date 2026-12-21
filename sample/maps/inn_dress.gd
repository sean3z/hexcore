extends Node3D

const FURN := "res://assets/kaykit/furniture/"
const REST := "res://assets/kaykit/restaurant/"
const LIGHT := "res://assets/kaykit/halloween/"

const PROPS := [
	{"path": FURN + "rug_rectangle_a.glb", "pos": Vector3(16.0, 0.02, 12.0), "yaw": 0.0, "scale": 1.4},
	{"path": FURN + "rug_oval_a.glb", "pos": Vector3(8.0, 0.02, 18.0), "yaw": 20.0, "scale": 1.2},
	{"path": FURN + "table_medium_long.glb", "pos": Vector3(10.0, 0.0, 10.0), "yaw": 0.0, "scale": 1.0},
	{"path": FURN + "table_medium.glb", "pos": Vector3(22.0, 0.0, 10.0), "yaw": 15.0, "scale": 1.0},
	{"path": FURN + "table_small.glb", "pos": Vector3(16.0, 0.0, 16.0), "yaw": 0.0, "scale": 1.0},
	{"path": FURN + "chair_a_wood.glb", "pos": Vector3(9.0, 0.0, 9.0), "yaw": 180.0, "scale": 1.0},
	{"path": FURN + "chair_b_wood.glb", "pos": Vector3(11.2, 0.0, 9.0), "yaw": 180.0, "scale": 1.0},
	{"path": FURN + "chair_a_wood.glb", "pos": Vector3(9.0, 0.0, 11.2), "yaw": 0.0, "scale": 1.0},
	{"path": FURN + "chair_b_wood.glb", "pos": Vector3(21.0, 0.0, 9.2), "yaw": 200.0, "scale": 1.0},
	{"path": FURN + "chair_stool_wood.glb", "pos": Vector3(23.2, 0.0, 11.0), "yaw": 40.0, "scale": 1.0},
	{"path": FURN + "chair_stool_wood.glb", "pos": Vector3(15.0, 0.0, 16.8), "yaw": 10.0, "scale": 1.0},
	{"path": REST + "plate.glb", "pos": Vector3(9.6, 1.02, 10.0), "yaw": 0.0, "scale": 1.0},
	{"path": REST + "stew_bowl.glb", "pos": Vector3(10.6, 1.02, 10.1), "yaw": 30.0, "scale": 1.0},
	{"path": REST + "food_dinner.glb", "pos": Vector3(22.0, 1.02, 10.0), "yaw": 12.0, "scale": 1.0},
	{"path": REST + "bowl.glb", "pos": Vector3(16.2, 1.02, 16.0), "yaw": 0.0, "scale": 1.0},
	{"path": REST + "plate_small.glb", "pos": Vector3(15.5, 1.02, 16.2), "yaw": 50.0, "scale": 1.0},
	{"path": FURN + "shelf_a_big.glb", "pos": Vector3(4.2, 0.0, 4.0), "yaw": 90.0, "scale": 1.0},
	{"path": FURN + "shelf_b_large.glb", "pos": Vector3(4.2, 0.0, 7.2), "yaw": 90.0, "scale": 1.0},
	{"path": FURN + "cabinet_medium.glb", "pos": Vector3(27.6, 0.0, 4.2), "yaw": -90.0, "scale": 1.0},
	{"path": FURN + "cabinet_small.glb", "pos": Vector3(27.6, 0.0, 7.0), "yaw": -90.0, "scale": 1.0},
	{"path": FURN + "cabinet_medium_decorated.glb", "pos": Vector3(27.4, 0.0, 18.5), "yaw": -90.0, "scale": 1.0},
	{"path": FURN + "book_set.glb", "pos": Vector3(4.4, 1.15, 4.0), "yaw": 90.0, "scale": 1.0},
	{"path": REST + "jar_a_medium.glb", "pos": Vector3(4.5, 1.15, 7.0), "yaw": 0.0, "scale": 1.0},
	{"path": REST + "jar_b_small.glb", "pos": Vector3(4.5, 1.15, 7.5), "yaw": 20.0, "scale": 1.0},
	{"path": FURN + "bed_single_a.glb", "pos": Vector3(7.5, 0.0, 14.8), "yaw": 90.0, "scale": 1.0},
	{"path": FURN + "bed_single_b.glb", "pos": Vector3(24.5, 0.0, 14.6), "yaw": -90.0, "scale": 1.0},
	{"path": FURN + "bed_double_a.glb", "pos": Vector3(26.2, 0.0, 12.4), "yaw": -90.0, "scale": 1.0},
	{"path": FURN + "table_low.glb", "pos": Vector3(8.0, 0.0, 18.6), "yaw": 0.0, "scale": 1.0},
	{"path": REST + "kitchentable_a.glb", "pos": Vector3(20.5, 0.0, 19.5), "yaw": 0.0, "scale": 1.0},
	{"path": REST + "cuttingboard.glb", "pos": Vector3(20.3, 1.02, 19.5), "yaw": 10.0, "scale": 1.0},
	{"path": REST + "knife.glb", "pos": Vector3(20.7, 1.05, 19.4), "yaw": 70.0, "scale": 1.0},
	{"path": REST + "pot_a_stew.glb", "pos": Vector3(16.0, 0.0, 20.4), "yaw": 0.0, "scale": 1.1},
	{"path": REST + "pot_b_stew.glb", "pos": Vector3(17.4, 0.0, 20.6), "yaw": 25.0, "scale": 1.0},
	{"path": REST + "pot_large.glb", "pos": Vector3(14.6, 0.0, 20.5), "yaw": -15.0, "scale": 1.0},
	{"path": REST + "crate_cheese.glb", "pos": Vector3(25.5, 0.0, 16.5), "yaw": 10.0, "scale": 1.0},
	{"path": REST + "crate_ham.glb", "pos": Vector3(26.6, 0.0, 15.4), "yaw": -20.0, "scale": 1.0},
	{"path": REST + "crate_carrots.glb", "pos": Vector3(24.4, 0.0, 15.6), "yaw": 35.0, "scale": 1.0},
	{"path": REST + "crate_potatoes.glb", "pos": Vector3(25.8, 0.0, 14.4), "yaw": 5.0, "scale": 1.0},
	{"path": REST + "crate.glb", "pos": Vector3(5.0, 0.0, 16.5), "yaw": 0.0, "scale": 1.0},
	{"path": REST + "food_stew.glb", "pos": Vector3(16.0, 0.55, 20.4), "yaw": 0.0, "scale": 1.0},
	{"path": FURN + "pictureframe_large_a.glb", "pos": Vector3(16.0, 2.2, 1.3), "yaw": 0.0, "scale": 1.2},
	{"path": FURN + "pictureframe_medium.glb", "pos": Vector3(10.0, 2.1, 1.3), "yaw": 0.0, "scale": 1.1},
	{"path": FURN + "pictureframe_small_a.glb", "pos": Vector3(22.0, 2.1, 1.3), "yaw": 0.0, "scale": 1.1},
	{"path": LIGHT + "candle_triple.glb", "pos": Vector3(10.0, 1.02, 10.4), "yaw": 0.0, "scale": 0.5},
	{"path": LIGHT + "candle_triple.glb", "pos": Vector3(22.0, 1.02, 10.4), "yaw": 20.0, "scale": 0.5},
	{"path": LIGHT + "lantern_standing.glb", "pos": Vector3(16.0, 0.0, 20.8), "yaw": 0.0, "scale": 0.5},
	{"path": LIGHT + "lantern_standing.glb", "pos": Vector3(6.5, 0.0, 12.0), "yaw": 0.0, "scale": 0.5},
]

func _ready() -> void:
	var root := Node3D.new()
	root.name = "InnDressing"
	add_child(root)
	for i in PROPS.size():
		_place(root, PROPS[i], i)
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

func _apply_fallback(node: Node) -> void:
	var extras := {
		"dungeon_stool": "res://assets/kaykit/extras/dungeon/stool.gltf",
		"dungeon_bar": "res://assets/kaykit/extras/dungeon/bar_straight_A.gltf",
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
