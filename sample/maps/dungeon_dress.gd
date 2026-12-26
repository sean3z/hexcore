extends Node3D

@export var layout_id := "ash_watch"

const DUNGEON := "res://assets/kaykit/dungeon/"
const HALLOWEEN := "res://assets/kaykit/halloween/"

const PROPS := {
	"ash_watch": [
		{"path": DUNGEON + "torch_lit.gltf.glb", "x": 4.0, "z": 4.0, "yaw": 0.0},
		{"path": DUNGEON + "torch_lit.gltf.glb", "x": 28.0, "z": 4.0, "yaw": 180.0},
		{"path": HALLOWEEN + "lantern_standing.glb", "x": 16.0, "z": 8.0, "yaw": 20.0},
		{"path": HALLOWEEN + "candle_triple.glb", "x": 12.0, "z": 16.0, "yaw": 0.0},
		{"path": DUNGEON + "pillar.gltf.glb", "x": 10.0, "z": 10.0, "yaw": 0.0},
		{"path": DUNGEON + "pillar.gltf.glb", "x": 22.0, "z": 10.0, "yaw": 0.0},
		{"path": DUNGEON + "chest.glb", "x": 26.0, "z": 18.0, "yaw": 40.0},
		{"path": HALLOWEEN + "coffin.glb", "x": 8.0, "z": 18.0, "yaw": 90.0},
	],
	"oath_keep": [
		{"path": DUNGEON + "torch_lit.gltf.glb", "x": 6.0, "z": 6.0, "yaw": 0.0},
		{"path": DUNGEON + "torch_lit.gltf.glb", "x": 26.0, "z": 6.0, "yaw": 180.0},
		{"path": HALLOWEEN + "lantern_standing.glb", "x": 16.0, "z": 14.0, "yaw": 0.0},
		{"path": DUNGEON + "banner_brown.gltf.glb", "x": 16.0, "z": 3.0, "yaw": 0.0},
		{"path": DUNGEON + "table_long.gltf.glb", "x": 16.0, "z": 12.0, "yaw": 90.0},
		{"path": DUNGEON + "chair.gltf.glb", "x": 14.0, "z": 12.0, "yaw": 90.0},
		{"path": DUNGEON + "chair.gltf.glb", "x": 18.0, "z": 12.0, "yaw": -90.0},
		{"path": DUNGEON + "chest.glb", "x": 28.0, "z": 18.0, "yaw": 10.0},
	],
}

func _ready() -> void:
	var props: Array = PROPS.get(layout_id, [])
	for entry in props:
		var path := str(entry.get("path", ""))
		if not ResourceLoader.exists(path):
			continue
		var packed: PackedScene = load(path)
		if packed == null:
			continue
		var node: Node3D = packed.instantiate()
		node.position = Vector3(float(entry.get("x", 0.0)), 0.0, float(entry.get("z", 0.0)))
		node.rotation_degrees = Vector3(0.0, float(entry.get("yaw", 0.0)), 0.0)
		add_child(node)
