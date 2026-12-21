extends Node3D

const FURN := "res://assets/kaykit/furniture/"
const LIGHT := "res://assets/kaykit/halloween/"
const EXTRAS_STAIRS := "res://assets/kaykit/extras/dungeon/stairs_wood.gltf"

const PROPS := [
	# West guest room
	{"path": FURN + "bed_single_a.glb", "pos": Vector3(4.2, 0.0, 3.4), "yaw": 90.0, "scale": 1.0},
	{"path": FURN + "cabinet_medium.glb", "pos": Vector3(2.2, 0.0, 2.0), "yaw": 90.0, "scale": 1.0},
	{"path": FURN + "table_small.glb", "pos": Vector3(6.4, 0.0, 2.2), "yaw": 0.0, "scale": 1.0},
	{"path": FURN + "chair_a_wood.glb", "pos": Vector3(6.4, 0.0, 3.3), "yaw": 0.0, "scale": 1.0},
	{"path": FURN + "shelf_b_small.glb", "pos": Vector3(3.4, 0.0, 1.3), "yaw": 0.0, "scale": 1.0},
	{"path": FURN + "pictureframe_medium.glb", "pos": Vector3(4.0, 2.0, 1.3), "yaw": 0.0, "scale": 1.0},
	{"path": LIGHT + "candle_triple.glb", "pos": Vector3(6.4, 1.02, 2.2), "yaw": 0.0, "scale": 0.45},
	{"path": FURN + "rug_oval_a.glb", "pos": Vector3(4.4, 0.02, 4.6), "yaw": 0.0, "scale": 0.8},
	# East guest room
	{"path": FURN + "bed_double_a.glb", "pos": Vector3(26.4, 0.0, 3.6), "yaw": -90.0, "scale": 1.0},
	{"path": FURN + "cabinet_small.glb", "pos": Vector3(29.4, 0.0, 2.0), "yaw": -90.0, "scale": 1.0},
	{"path": FURN + "table_small.glb", "pos": Vector3(23.6, 0.0, 2.2), "yaw": 0.0, "scale": 1.0},
	{"path": FURN + "chair_b_wood.glb", "pos": Vector3(23.6, 0.0, 3.3), "yaw": 0.0, "scale": 1.0},
	{"path": FURN + "shelf_b_small.glb", "pos": Vector3(27.2, 0.0, 1.3), "yaw": 0.0, "scale": 1.0},
	{"path": FURN + "pictureframe_small_a.glb", "pos": Vector3(26.0, 2.0, 1.3), "yaw": 0.0, "scale": 1.0},
	{"path": LIGHT + "lantern_standing.glb", "pos": Vector3(22.4, 0.0, 2.0), "yaw": 0.0, "scale": 0.45},
	# South-west guest room
	{"path": FURN + "bed_single_b.glb", "pos": Vector3(4.2, 0.0, 16.6), "yaw": 90.0, "scale": 1.0},
	{"path": FURN + "cabinet_medium.glb", "pos": Vector3(2.3, 0.0, 18.8), "yaw": 90.0, "scale": 1.0},
	{"path": FURN + "table_low.glb", "pos": Vector3(6.6, 0.0, 18.4), "yaw": 0.0, "scale": 0.8},
	{"path": FURN + "chair_a_wood.glb", "pos": Vector3(6.6, 0.0, 17.2), "yaw": 180.0, "scale": 1.0},
	{"path": FURN + "pictureframe_large_a.glb", "pos": Vector3(4.2, 2.0, 14.8), "yaw": 180.0, "scale": 1.0},
	{"path": LIGHT + "candle_triple.glb", "pos": Vector3(6.6, 0.52, 18.4), "yaw": 10.0, "scale": 0.45},
	{"path": "res://assets/kaykit/restaurant/pot_a.glb", "pos": Vector3(2.3, 1.05, 18.8), "yaw": 20.0, "scale": 0.28},
	# South-east guest room
	{"path": FURN + "bed_single_a.glb", "pos": Vector3(26.6, 0.0, 16.6), "yaw": -90.0, "scale": 1.0},
	{"path": FURN + "cabinet_small.glb", "pos": Vector3(29.4, 0.0, 18.6), "yaw": -90.0, "scale": 1.0},
	{"path": FURN + "table_small.glb", "pos": Vector3(23.6, 0.0, 18.4), "yaw": 0.0, "scale": 1.0},
	{"path": FURN + "chair_b_wood.glb", "pos": Vector3(23.6, 0.0, 17.3), "yaw": 180.0, "scale": 1.0},
	{"path": FURN + "shelf_a_big.glb", "pos": Vector3(26.8, 0.0, 14.8), "yaw": 180.0, "scale": 1.0},
	{"path": FURN + "pictureframe_medium.glb", "pos": Vector3(25.4, 2.0, 14.8), "yaw": 180.0, "scale": 1.0},
	{"path": LIGHT + "lantern_standing.glb", "pos": Vector3(22.6, 0.0, 18.6), "yaw": 0.0, "scale": 0.45},
	# Hall lanterns
	{"path": LIGHT + "lantern_standing.glb", "pos": Vector3(15.2, 0.0, 8.0), "yaw": 0.0, "scale": 0.5},
	{"path": LIGHT + "lantern_standing.glb", "pos": Vector3(16.8, 0.0, 14.0), "yaw": 0.0, "scale": 0.5},
	{"path": FURN + "rug_rectangle_a.glb", "pos": Vector3(16.0, 0.02, 12.0), "yaw": 90.0, "scale": 1.1},
]

func _ready() -> void:
	var root := Node3D.new()
	root.name = "UpstairsDressing"
	add_child(root)
	for i in PROPS.size():
		_place(root, PROPS[i], i)
	_place_stairs(root)

func _place(parent: Node3D, prop: Dictionary, index: int) -> void:
	var node := _instance_model(str(prop.get("path", "")))
	if node == null:
		return
	node.name = "UpstairsProp_%d" % index
	node.position = prop.get("pos", Vector3.ZERO)
	node.rotation_degrees.y = float(prop.get("yaw", 0.0))
	node.scale = Vector3.ONE * float(prop.get("scale", 1.0))
	parent.add_child(node)
	if str(prop.get("path", "")).contains("rug_"):
		_dress_rug(node)

func _dress_rug(node: Node) -> void:
	var mat := StandardMaterial3D.new()
	mat.albedo_color = Color(0.42, 0.18, 0.16)
	mat.roughness = 0.92
	_paint_meshes(node, mat)

func _paint_meshes(node: Node, mat: Material) -> void:
	if node is MeshInstance3D:
		(node as MeshInstance3D).material_override = mat
	for child in node.get_children():
		_paint_meshes(child, mat)

func _place_stairs(parent: Node3D) -> void:
	var stairs := Node3D.new()
	stairs.name = "UpstairsStairs"
	stairs.position = Vector3(17.0, 0.0, 21.6)
	parent.add_child(stairs)
	if _asset_exists(EXTRAS_STAIRS):
		var mesh := _instance_model(EXTRAS_STAIRS)
		if mesh != null:
			mesh.scale = Vector3.ONE * 0.55
			stairs.add_child(mesh)
			return
	var wood := StandardMaterial3D.new()
	wood.albedo_color = Color(0.42, 0.28, 0.16)
	wood.roughness = 0.9
	for i in 8:
		var step := MeshInstance3D.new()
		var box := BoxMesh.new()
		box.size = Vector3(2.2, 0.18, 0.42)
		step.mesh = box
		step.material_override = wood
		step.position = Vector3(0.0, 0.09 + float(i) * 0.18, -1.4 + float(i) * 0.38)
		stairs.add_child(step)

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
