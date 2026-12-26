extends Node3D

@export var layout_id := "ash_watch"

const DUNGEON := "res://assets/kaykit/dungeon/"
const HALLOWEEN := "res://assets/kaykit/halloween/"
const CELL := 2.0

const PROPS := {
	"ash_watch": [
		{"path": DUNGEON + "torch_lit.gltf.glb", "x": 3.0, "z": 3.0, "yaw": 0.0, "scale": 1.4},
		{"path": DUNGEON + "torch_lit.gltf.glb", "x": 29.0, "z": 3.0, "yaw": 180.0, "scale": 1.4},
		{"path": DUNGEON + "torch_mounted.gltf.glb", "x": 16.0, "z": 1.2, "yaw": 0.0, "scale": 1.3},
		{"path": HALLOWEEN + "lantern_standing.glb", "x": 8.0, "z": 18.0, "yaw": 20.0, "scale": 1.2},
		{"path": HALLOWEEN + "candle_triple.glb", "x": 18.0, "z": 14.0, "yaw": 0.0, "scale": 1.3},
		{"path": DUNGEON + "pillar.gltf.glb", "x": 10.0, "z": 10.0, "yaw": 0.0, "scale": 1.2},
		{"path": DUNGEON + "pillar.gltf.glb", "x": 22.0, "z": 10.0, "yaw": 0.0, "scale": 1.2},
		{"path": DUNGEON + "chest.glb", "x": 26.0, "z": 18.0, "yaw": 40.0, "scale": 1.1},
		{"path": HALLOWEEN + "coffin.glb", "x": 6.0, "z": 16.0, "yaw": 90.0, "scale": 1.1},
		{"path": DUNGEON + "banner_brown.gltf.glb", "x": 16.0, "z": 2.0, "yaw": 0.0, "scale": 1.2},
		{"path": DUNGEON + "table_long.gltf.glb", "x": 20.0, "z": 16.0, "yaw": 0.0, "scale": 1.0},
		{"path": DUNGEON + "chair.gltf.glb", "x": 20.0, "z": 14.5, "yaw": 180.0, "scale": 1.0},
	],
	"oath_keep": [
		{"path": DUNGEON + "torch_lit.gltf.glb", "x": 4.0, "z": 4.0, "yaw": 0.0, "scale": 1.4},
		{"path": DUNGEON + "torch_lit.gltf.glb", "x": 28.0, "z": 4.0, "yaw": 180.0, "scale": 1.4},
		{"path": DUNGEON + "torch_mounted.gltf.glb", "x": 16.0, "z": 1.2, "yaw": 0.0, "scale": 1.3},
		{"path": HALLOWEEN + "lantern_standing.glb", "x": 16.0, "z": 12.0, "yaw": 0.0, "scale": 1.3},
		{"path": HALLOWEEN + "candle_triple.glb", "x": 12.0, "z": 14.0, "yaw": 0.0, "scale": 1.3},
		{"path": DUNGEON + "banner_brown.gltf.glb", "x": 16.0, "z": 2.2, "yaw": 0.0, "scale": 1.3},
		{"path": DUNGEON + "table_long.gltf.glb", "x": 16.0, "z": 12.0, "yaw": 90.0, "scale": 1.1},
		{"path": DUNGEON + "chair.gltf.glb", "x": 13.5, "z": 12.0, "yaw": 90.0, "scale": 1.0},
		{"path": DUNGEON + "chair.gltf.glb", "x": 18.5, "z": 12.0, "yaw": -90.0, "scale": 1.0},
		{"path": DUNGEON + "chest.glb", "x": 28.0, "z": 18.0, "yaw": 10.0, "scale": 1.1},
		{"path": DUNGEON + "pillar.gltf.glb", "x": 8.0, "z": 8.0, "yaw": 0.0, "scale": 1.2},
		{"path": DUNGEON + "pillar.gltf.glb", "x": 24.0, "z": 8.0, "yaw": 0.0, "scale": 1.2},
	],
}

func _ready() -> void:
	_build_room()
	var props: Array = PROPS.get(layout_id, [])
	for entry in props:
		_place(str(entry.get("path", "")), float(entry.get("x", 0.0)), float(entry.get("z", 0.0)), float(entry.get("yaw", 0.0)), float(entry.get("scale", 1.0)))
	if layout_id == "oath_keep":
		_place(DUNGEON + "chest.glb", 6.0, 18.0, 20.0, 1.1)
		_place(HALLOWEEN + "lantern_standing.glb", 7.4, 17.2, 0.0, 1.2)
	elif layout_id == "ash_watch":
		_place(DUNGEON + "chest.glb", 26.0, 18.0, -15.0, 1.1)
		_place(HALLOWEEN + "candle_triple.glb", 24.6, 17.4, 0.0, 1.2)

func _build_room() -> void:
	var floor_path := DUNGEON + "floor_wood_large.gltf.glb"
	for x in 8:
		for z in 6:
			_place(floor_path, 2.0 + x * 4.0, 2.0 + z * 4.0, 0.0, 1.0)
	var wall := DUNGEON + "wall.gltf.glb"
	for x in 8:
		_place(wall, 2.0 + x * 4.0, 0.4, 0.0, 1.0)
		_place(wall, 2.0 + x * 4.0, 23.6, 180.0, 1.0)
	for z in 6:
		_place(DUNGEON + "wall_pillar.gltf.glb", 0.4, 2.0 + z * 4.0, 90.0, 1.0)
		_place(DUNGEON + "wall_pillar.gltf.glb", 31.6, 2.0 + z * 4.0, -90.0, 1.0)

func _place(path: String, x: float, z: float, yaw: float, scale: float) -> void:
	if not ResourceLoader.exists(path):
		return
	var packed: PackedScene = load(path)
	if packed == null:
		return
	var node: Node3D = packed.instantiate()
	node.position = Vector3(x, 0.0, z)
	node.rotation_degrees = Vector3(0.0, yaw, 0.0)
	node.scale = Vector3.ONE * scale
	add_child(node)

func _build_hearth(at: Vector3) -> void:
	var hearth := Node3D.new()
	hearth.name = "Hearth"
	hearth.position = at
	add_child(hearth)
	var stone := StandardMaterial3D.new()
	stone.albedo_color = Color(0.28, 0.24, 0.20)
	var fire_mat := StandardMaterial3D.new()
	fire_mat.albedo_color = Color(1.0, 0.45, 0.12)
	fire_mat.emission_enabled = true
	fire_mat.emission = Color(1.0, 0.4, 0.1)
	fire_mat.emission_energy_multiplier = 2.4
	_box(hearth, Vector3(2.2, 1.6, 1.2), Vector3(0.0, 0.8, 0.0), stone)
	_box(hearth, Vector3(1.2, 0.7, 0.5), Vector3(0.0, 0.45, 0.4), fire_mat)
	var light := OmniLight3D.new()
	light.name = "HearthLight"
	light.light_color = Color(1.0, 0.62, 0.32)
	light.light_energy = 3.8
	light.omni_range = 10.0
	light.position = Vector3(0.0, 1.2, 0.4)
	hearth.add_child(light)

func _box(parent: Node3D, size: Vector3, pos: Vector3, material: Material) -> void:
	var mesh := MeshInstance3D.new()
	var box := BoxMesh.new()
	box.size = size
	mesh.mesh = box
	mesh.material_override = material
	mesh.position = pos
	parent.add_child(mesh)
