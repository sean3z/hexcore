extends Node3D

@export var layout_id := "square"

const CELL := 2.0
const FOREST := "res://assets/kaykit/forest/"
const EXTRAS_FOREST := "res://assets/kaykit/extras/forest/"
const MEDIEVAL := "res://assets/kaykit/medieval/"

const FREE := {
	"tree_1_a": FOREST + "tree_1_a_color1.glb",
	"tree_1_b": FOREST + "tree_1_b_color1.glb",
	"tree_2_a": FOREST + "tree_2_a_color1.glb",
	"tree_2_c": FOREST + "tree_2_c_color1.glb",
	"tree_3_a": FOREST + "tree_3_a_color1.glb",
	"tree_4_a": FOREST + "tree_4_a_color1.glb",
	"tree_bare_1_a": FOREST + "tree_bare_1_a_color1.glb",
	"tree_bare_2_b": FOREST + "tree_bare_2_b_color1.glb",
	"bush_1_a": FOREST + "bush_1_a_color1.glb",
	"bush_1_e": FOREST + "bush_1_e_color1.glb",
	"bush_2_c": FOREST + "bush_2_c_color1.glb",
	"bush_3_a": FOREST + "bush_3_a_color1.glb",
	"bush_4_b": FOREST + "bush_4_b_color1.glb",
	"bush_4_e": FOREST + "bush_4_e_color1.glb",
	"grass_1_a": FOREST + "grass_1_a_color1.glb",
	"grass_1_c": FOREST + "grass_1_c_color1.glb",
	"grass_2_b": FOREST + "grass_2_b_color1.glb",
	"grass_2_d": FOREST + "grass_2_d_color1.glb",
	"rock_1_a": FOREST + "rock_1_a_color1.glb",
	"rock_1_j": FOREST + "rock_1_j_color1.glb",
	"rock_2_c": FOREST + "rock_2_c_color1.glb",
	"rock_2_g": FOREST + "rock_2_g_color1.glb",
	"rock_3_e": FOREST + "rock_3_e_color1.glb",
	"rock_3_m": FOREST + "rock_3_m_color1.glb",
	"building_home_a_red": MEDIEVAL + "building_home_a_red.glb",
	"building_home_b_yellow": MEDIEVAL + "building_home_b_yellow.glb",
	"building_tavern_red": MEDIEVAL + "building_tavern_red.glb",
	"building_market_yellow": MEDIEVAL + "building_market_yellow.glb",
	"building_well_blue": MEDIEVAL + "building_well_blue.glb",
	"building_blacksmith_green": MEDIEVAL + "building_blacksmith_green.glb",
	"building_church_blue": MEDIEVAL + "building_church_blue.glb",
	"fence_wood_straight": MEDIEVAL + "fence_wood_straight.glb",
	"fence_wood_straight_gate": MEDIEVAL + "fence_wood_straight_gate.glb",
	"barrel": MEDIEVAL + "barrel.glb",
	"crate_a_small": MEDIEVAL + "crate_a_small.glb",
	"crate_a_big": MEDIEVAL + "crate_a_big.glb",
	"sack": MEDIEVAL + "sack.glb",
	"tent": MEDIEVAL + "tent.glb",
}

const SCALE := {
	"tree_1_a": 0.78, "tree_1_b": 0.78, "tree_2_a": 0.74, "tree_2_c": 0.74,
	"tree_3_a": 0.85, "tree_4_a": 0.70, "tree_bare_1_a": 1.00, "tree_bare_2_b": 0.76,
	"tree_2_a_color3": 0.74, "tree_5_a": 0.70,
	"bush_1_a": 2.4, "bush_1_e": 1.10, "bush_2_c": 0.70, "bush_3_a": 1.60,
	"bush_4_b": 1.20, "bush_4_e": 0.75, "bush_1_a_color4": 2.4,
	"grass_1_a": 0.70, "grass_1_c": 0.70, "grass_2_b": 0.48, "grass_2_d": 0.48,
	"rock_1_a": 1.5, "rock_1_j": 0.42, "rock_2_c": 1.3, "rock_2_g": 0.45,
	"rock_3_e": 1.15, "rock_3_m": 0.40, "rock_4_a": 1.2,
	"building_home_a_red": 7.2, "building_home_b_yellow": 7.0, "building_tavern_red": 6.4,
	"building_market_yellow": 5.6, "building_well_blue": 4.4, "building_blacksmith_green": 6.2,
	"building_church_blue": 6.6, "fence_wood_straight": 3.2, "fence_wood_straight_gate": 3.2,
	"barrel": 2.4, "crate_a_small": 2.2, "crate_a_big": 2.4, "sack": 2.2, "tent": 3.4,
}

const EXTRAS_SWAP := {
	"tree_2_a": EXTRAS_FOREST + "Tree_2_A_Color3.gltf",
	"tree_4_a": EXTRAS_FOREST + "Tree_5_A_Color1.gltf",
	"bush_1_a": EXTRAS_FOREST + "Bush_1_A_Color4.gltf",
	"rock_3_e": EXTRAS_FOREST + "Rock_4_A_Color1.gltf",
}

const LAYOUTS := {
	"square": {
		"grass_seed": 11,
		"grass_count": 48,
		"plaza": true,
		"props": [
			{"id": "tree_2_a", "x": 0, "y": 0, "yaw": 20},
			{"id": "tree_3_a", "x": 15, "y": 0, "yaw": 80},
			{"id": "tree_1_b", "x": 0, "y": 11, "yaw": 140},
			{"id": "tree_4_a", "x": 15, "y": 11, "yaw": 200},
			{"id": "tree_1_a", "x": 3, "y": 0, "yaw": 40},
			{"id": "tree_bare_1_a", "x": 12, "y": 0, "yaw": 10},
			{"id": "tree_2_c", "x": 0, "y": 2, "yaw": 60},
			{"id": "tree_3_a", "x": 15, "y": 2, "yaw": 250},
			{"id": "tree_1_b", "x": 0, "y": 9, "yaw": 300},
			{"id": "tree_2_a", "x": 15, "y": 9, "yaw": 15},
			{"id": "bush_1_e", "x": 2, "y": 1, "yaw": 0},
			{"id": "bush_4_b", "x": 13, "y": 1, "yaw": 40},
			{"id": "bush_2_c", "x": 2, "y": 10, "yaw": 80},
			{"id": "bush_3_a", "x": 13, "y": 10, "yaw": 120},
			{"id": "bush_1_a", "x": 5, "y": 1, "yaw": 20},
			{"id": "bush_4_e", "x": 10, "y": 10, "yaw": 70},
			{"id": "rock_1_j", "x": 4, "y": 10, "yaw": 15},
			{"id": "rock_2_c", "x": 11, "y": 1, "yaw": 50},
			{"id": "rock_3_e", "x": 14, "y": 3, "yaw": 90},
			{"id": "rock_1_a", "x": 1, "y": 3, "yaw": 0},
			{"id": "rock_2_g", "x": 7, "y": 11, "yaw": 30},
			{"id": "rock_3_m", "x": 8, "y": 0, "yaw": 10},
			{"id": "building_tavern_red", "x": 8.0, "y": 0.4, "yaw": 180},
			{"id": "building_home_a_red", "x": 0.3, "y": 3.2, "yaw": 90},
			{"id": "building_home_b_yellow", "x": 15.6, "y": 3.4, "yaw": -90},
			{"id": "building_church_blue", "x": 3.4, "y": 11.4, "yaw": 0},
			{"id": "building_well_blue", "x": 8, "y": 8.6, "yaw": 20},
			{"id": "fence_wood_straight", "x": 5.2, "y": -0.8, "yaw": 0},
			{"id": "fence_wood_straight_gate", "x": 10.6, "y": -0.8, "yaw": 0},
			{"id": "barrel", "x": 6.4, "y": 9.4, "yaw": 15},
			{"id": "crate_a_small", "x": 9.5, "y": 9.3, "yaw": 40},
			{"id": "sack", "x": 7.2, "y": 9.5, "yaw": 0},
		],
	},
	"market": {
		"grass_seed": 23,
		"grass_count": 40,
		"plaza": true,
		"props": [
			{"id": "tree_1_a", "x": 0, "y": 0, "yaw": 25},
			{"id": "tree_4_a", "x": 15, "y": 0, "yaw": 70},
			{"id": "tree_2_c", "x": 0, "y": 11, "yaw": 160},
			{"id": "tree_3_a", "x": 15, "y": 11, "yaw": 210},
			{"id": "tree_2_a", "x": 4, "y": 0, "yaw": 45},
			{"id": "tree_bare_2_b", "x": 11, "y": 11, "yaw": 5},
			{"id": "bush_1_e", "x": 1, "y": 1, "yaw": 10},
			{"id": "bush_2_c", "x": 14, "y": 1, "yaw": 50},
			{"id": "bush_3_a", "x": 1, "y": 10, "yaw": 90},
			{"id": "bush_4_b", "x": 14, "y": 10, "yaw": 130},
			{"id": "bush_4_e", "x": 6, "y": 10, "yaw": 20},
			{"id": "rock_1_j", "x": 3, "y": 10, "yaw": 0},
			{"id": "rock_2_c", "x": 12, "y": 1, "yaw": 40},
			{"id": "rock_3_m", "x": 13, "y": 9, "yaw": 80},
			{"id": "rock_1_a", "x": 2, "y": 8, "yaw": 15},
			{"id": "building_market_yellow", "x": 8.0, "y": 0.5, "yaw": 180},
			{"id": "building_blacksmith_green", "x": 15.5, "y": 8.4, "yaw": -90},
			{"id": "building_home_a_red", "x": 0.3, "y": 8.2, "yaw": 90},
			{"id": "barrel", "x": 5.2, "y": 2.2, "yaw": 10},
			{"id": "crate_a_big", "x": 10.6, "y": 2.1, "yaw": 25},
			{"id": "sack", "x": 11.4, "y": 2.4, "yaw": 0},
			{"id": "fence_wood_straight", "x": 4, "y": 12.6, "yaw": 0},
			{"id": "fence_wood_straight", "x": 12, "y": 12.6, "yaw": 0},
		],
	},
	"pasture": {
		"grass_seed": 37,
		"grass_count": 140,
		"plaza": false,
		"props": [
			{"id": "tree_3_a", "x": 0, "y": 0, "yaw": 10},
			{"id": "tree_2_a", "x": 15, "y": 0, "yaw": 40},
			{"id": "tree_4_a", "x": 0, "y": 11, "yaw": 90},
			{"id": "tree_1_b", "x": 15, "y": 11, "yaw": 180},
			{"id": "tree_1_a", "x": 3, "y": 0, "yaw": 70},
			{"id": "tree_2_c", "x": 12, "y": 0, "yaw": 20},
			{"id": "tree_bare_1_a", "x": 0, "y": 3, "yaw": 110},
			{"id": "tree_3_a", "x": 15, "y": 8, "yaw": 250},
			{"id": "tree_4_a", "x": 5, "y": 11, "yaw": 15},
			{"id": "tree_2_a", "x": 11, "y": 11, "yaw": 55},
			{"id": "bush_1_e", "x": 2, "y": 2, "yaw": 0},
			{"id": "bush_2_c", "x": 13, "y": 2, "yaw": 30},
			{"id": "bush_3_a", "x": 2, "y": 9, "yaw": 60},
			{"id": "bush_4_e", "x": 10, "y": 9, "yaw": 90},
			{"id": "bush_1_a", "x": 6, "y": 1, "yaw": 15},
			{"id": "bush_4_b", "x": 9, "y": 10, "yaw": 45},
			{"id": "rock_3_e", "x": 4, "y": 9, "yaw": 20},
			{"id": "rock_2_g", "x": 14, "y": 4, "yaw": 70},
			{"id": "rock_1_j", "x": 1, "y": 8, "yaw": 5},
			{"id": "rock_3_m", "x": 12, "y": 10, "yaw": 35},
			{"id": "rock_2_c", "x": 7, "y": 2, "yaw": 80},
		],
	},
	"campsite": {
		"grass_seed": 41,
		"grass_count": 36,
		"plaza": false,
		"clear_center": true,
		"props": [
			{"id": "tree_bare_1_a", "x": 0, "y": 0, "yaw": 15},
			{"id": "tree_2_a", "x": 15, "y": 0, "yaw": 50},
			{"id": "tree_3_a", "x": 0, "y": 11, "yaw": 100},
			{"id": "tree_4_a", "x": 15, "y": 11, "yaw": 190},
			{"id": "tree_1_a", "x": 1, "y": 2, "yaw": 30},
			{"id": "tree_1_b", "x": 14, "y": 2, "yaw": 75},
			{"id": "tree_2_c", "x": 1, "y": 9, "yaw": 140},
			{"id": "tree_bare_2_b", "x": 14, "y": 9, "yaw": 220},
			{"id": "bush_1_e", "x": 2, "y": 1, "yaw": 10},
			{"id": "bush_3_a", "x": 13, "y": 1, "yaw": 40},
			{"id": "bush_2_c", "x": 2, "y": 10, "yaw": 80},
			{"id": "bush_4_b", "x": 13, "y": 10, "yaw": 120},
			{"id": "rock_1_a", "x": 7, "y": 5, "yaw": 0},
			{"id": "rock_1_a", "x": 9, "y": 5, "yaw": 40},
			{"id": "rock_1_a", "x": 7, "y": 7, "yaw": 80},
			{"id": "rock_1_a", "x": 9, "y": 7, "yaw": 120},
			{"id": "tent", "x": 4.4, "y": 8.6, "yaw": 30},
			{"id": "tent", "x": 11.6, "y": 8.6, "yaw": -20},
			{"id": "barrel", "x": 5.4, "y": 4.0, "yaw": 0},
			{"id": "crate_a_small", "x": 10.6, "y": 4.0, "yaw": 25},
		],
	},
	"oath_road": {
		"grass_seed": 71,
		"grass_count": 80,
		"plaza": false,
		"props": [
			{"id": "tree_bare_1_a", "x": 0, "y": 1, "yaw": 20},
			{"id": "tree_2_a", "x": 15, "y": 0, "yaw": 70},
			{"id": "tree_bare_2_b", "x": 1, "y": 10, "yaw": 140},
			{"id": "tree_3_a", "x": 14, "y": 11, "yaw": 200},
			{"id": "bush_2_c", "x": 3, "y": 2, "yaw": 10},
			{"id": "bush_4_e", "x": 12, "y": 9, "yaw": 40},
			{"id": "rock_2_c", "x": 6, "y": 1, "yaw": 15},
			{"id": "rock_1_a", "x": 9, "y": 10, "yaw": 80},
			{"id": "fence_wood_straight", "x": 4, "y": 0.2, "yaw": 0},
			{"id": "fence_wood_straight", "x": 11, "y": 0.2, "yaw": 0},
			{"id": "crate_a_big", "x": 7.5, "y": 8.5, "yaw": 20},
			{"id": "barrel", "x": 8.6, "y": 8.2, "yaw": 0},
			{"id": "fence_wood_straight", "x": 2, "y": 11.2, "yaw": 0},
			{"id": "fence_wood_straight", "x": 6, "y": 11.2, "yaw": 0},
			{"id": "fence_wood_straight", "x": 10, "y": 11.2, "yaw": 0},
			{"id": "crate_a_small", "x": 3.2, "y": 6.4, "yaw": 15},
			{"id": "sack", "x": 4.1, "y": 6.8, "yaw": 0},
			{"id": "barrel", "x": 12.4, "y": 6.2, "yaw": 20},
			{"id": "building_home_a_red", "x": 8, "y": 0.4, "yaw": 180},
			{"id": "tent", "x": 13.2, "y": 8.4, "yaw": -30},
			{"id": "rock_3_e", "x": 1.2, "y": 8.5, "yaw": 40},
			{"id": "bush_1_e", "x": 14.2, "y": 5.5, "yaw": 10},
		],
	},
	"drowned_mill": {
		"grass_seed": 89,
		"grass_count": 70,
		"plaza": false,
		"props": [
			{"id": "tree_bare_2_b", "x": 0, "y": 0, "yaw": 30},
			{"id": "tree_1_b", "x": 15, "y": 1, "yaw": 90},
			{"id": "tree_bare_1_a", "x": 0, "y": 11, "yaw": 160},
			{"id": "bush_1_e", "x": 2, "y": 8, "yaw": 20},
			{"id": "rock_3_e", "x": 13, "y": 9, "yaw": 50},
			{"id": "building_home_b_yellow", "x": 8, "y": 1.2, "yaw": 180},
			{"id": "crate_a_big", "x": 5, "y": 8, "yaw": 10},
			{"id": "sack", "x": 6.2, "y": 8.4, "yaw": 0},
			{"id": "barrel", "x": 10.5, "y": 7.6, "yaw": 25},
			{"id": "building_blacksmith_green", "x": 12.5, "y": 1.0, "yaw": 200},
			{"id": "fence_wood_straight", "x": 3, "y": 10.6, "yaw": 0},
			{"id": "fence_wood_straight", "x": 7, "y": 10.6, "yaw": 0},
			{"id": "crate_a_small", "x": 4.2, "y": 5.5, "yaw": 30},
			{"id": "barrel", "x": 9.2, "y": 9.2, "yaw": 0},
			{"id": "sack", "x": 11.4, "y": 6.4, "yaw": 15},
			{"id": "rock_2_c", "x": 14.2, "y": 8.8, "yaw": 70},
			{"id": "bush_3_a", "x": 1.4, "y": 3.2, "yaw": 25},
			{"id": "tree_bare_2_b", "x": 15, "y": 10, "yaw": 120},
		],
	},
	"mill_yard": {
		"grass_seed": 53,
		"grass_count": 100,
		"plaza": false,
		"props": [
			{"id": "tree_2_c", "x": 0, "y": 0, "yaw": 20},
			{"id": "tree_4_a", "x": 15, "y": 0, "yaw": 60},
			{"id": "tree_1_b", "x": 0, "y": 11, "yaw": 130},
			{"id": "tree_3_a", "x": 15, "y": 11, "yaw": 200},
			{"id": "tree_bare_2_b", "x": 3, "y": 0, "yaw": 10},
			{"id": "tree_1_a", "x": 12, "y": 11, "yaw": 45},
			{"id": "bush_2_c", "x": 2, "y": 2, "yaw": 0},
			{"id": "bush_4_e", "x": 13, "y": 2, "yaw": 35},
			{"id": "bush_1_e", "x": 2, "y": 9, "yaw": 70},
			{"id": "bush_3_a", "x": 13, "y": 9, "yaw": 110},
			{"id": "rock_3_m", "x": 5, "y": 10, "yaw": 20},
			{"id": "rock_2_g", "x": 10, "y": 1, "yaw": 55},
			{"id": "rock_1_j", "x": 14, "y": 4, "yaw": 90},
			{"id": "rock_3_e", "x": 1, "y": 4, "yaw": 15},
		],
	},
}

func _ready() -> void:
	_prepare_outdoor_ground()
	_dress()

func _prepare_outdoor_ground() -> void:
	var grass := get_node_or_null("Grass")
	if grass is MeshInstance3D:
		(grass as MeshInstance3D).cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	var floors := get_node_or_null("Floors")
	if floors != null:
		floors.visible = false
		_disable_shadows(floors)

func _disable_shadows(node: Node) -> void:
	if node is GeometryInstance3D:
		(node as GeometryInstance3D).cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	for child in node.get_children():
		_disable_shadows(child)

func _dress() -> void:
	var layout: Dictionary = LAYOUTS.get(layout_id, {})
	if layout.is_empty():
		return
	var dressing := Node3D.new()
	dressing.name = "Dressing"
	add_child(dressing)
	_apply_extras_terrain()
	for prop in layout.get("props", []):
		_place_prop(dressing, prop)
	_place_grass(dressing, int(layout.get("grass_seed", 1)), int(layout.get("grass_count", 60)), bool(layout.get("plaza", false)), bool(layout.get("clear_center", false)))

func _cell_pos(x: float, y: float) -> Vector3:
	return Vector3((x + 0.5) * CELL, 0.0, (y + 0.5) * CELL)

func _place_prop(parent: Node3D, prop: Dictionary) -> void:
	var id := str(prop.get("id", ""))
	var path := _resolve_model(id)
	var node := _instance_model(path)
	if node == null:
		return
	node.name = "%s_%s_%s" % [id, str(prop.get("x", 0)), str(prop.get("y", 0))]
	var pos := _cell_pos(float(prop.get("x", 0)), float(prop.get("y", 0)))
	if prop.has("wx"):
		pos = Vector3(float(prop.get("wx", 0.0)), 0.0, float(prop.get("wz", 0.0)))
	node.position = pos
	node.rotation_degrees.y = float(prop.get("yaw", 0))
	var scale := float(SCALE.get(id, 1.0))
	if EXTRAS_SWAP.has(id) and _asset_exists(str(EXTRAS_SWAP[id])):
		if id == "tree_4_a":
			scale = float(SCALE.get("tree_5_a", scale))
		elif id == "bush_1_a":
			scale = float(SCALE.get("bush_1_a_color4", scale))
		elif id == "rock_3_e":
			scale = float(SCALE.get("rock_4_a", scale))
		elif id == "tree_2_a":
			scale = float(SCALE.get("tree_2_a_color3", scale))
	node.scale = Vector3.ONE * scale
	parent.add_child(node)

func _resolve_model(id: String) -> String:
	if EXTRAS_SWAP.has(id) and _asset_exists(str(EXTRAS_SWAP[id])):
		return str(EXTRAS_SWAP[id])
	return str(FREE.get(id, ""))

func _place_grass(parent: Node3D, seed: int, count: int, plaza: bool, clear_center: bool) -> void:
	var meshes := ["grass_1_a", "grass_1_c", "grass_2_b", "grass_2_d"]
	var rng := RandomNumberGenerator.new()
	rng.seed = seed
	for mesh_id in meshes:
		var path := str(FREE[mesh_id])
		var source := _instance_model(path)
		if source == null:
			continue
		var mesh := _first_mesh(source)
		source.free()
		if mesh == null:
			continue
		var mm := MultiMesh.new()
		mm.transform_format = MultiMesh.TRANSFORM_3D
		mm.mesh = mesh
		var xforms: Array[Transform3D] = []
		var attempts := 0
		while xforms.size() < int(count / meshes.size()) and attempts < count * 4:
			attempts += 1
			var cx := rng.randi_range(0, 15)
			var cy := rng.randi_range(0, 11)
			if plaza and cx >= 3 and cx <= 12 and cy >= 3 and cy <= 8:
				continue
			if clear_center and cx >= 4 and cx <= 11 and cy >= 3 and cy <= 8:
				continue
			if cy == 5 or cy == 6:
				continue
			var origin := _cell_pos(cx, cy)
			origin.x += rng.randf_range(-0.7, 0.7)
			origin.z += rng.randf_range(-0.7, 0.7)
			var basis := Basis.from_euler(Vector3(0.0, rng.randf() * TAU, 0.0))
			var s := float(SCALE[mesh_id]) * rng.randf_range(0.85, 1.2)
			basis = basis.scaled(Vector3.ONE * s)
			xforms.append(Transform3D(basis, origin))
		mm.instance_count = xforms.size()
		for i in xforms.size():
			mm.set_instance_transform(i, xforms[i])
		var inst := MultiMeshInstance3D.new()
		inst.name = "GrassMM_%s" % mesh_id
		inst.multimesh = mm
		inst.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		parent.add_child(inst)

func _apply_extras_terrain() -> void:
	# Forest extras hills read as hex tiles, so the free flat ground stays.
	# Color-variant trees, bushes, and rocks still swap in when extras exist.
	return

func _asset_exists(path: String) -> bool:
	if path == "":
		return false
	if ResourceLoader.exists(path):
		return true
	var fs := path
	if fs.begins_with("res://"):
		fs = ProjectSettings.globalize_path(fs)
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
	var fs := path
	if fs.begins_with("res://"):
		fs = ProjectSettings.globalize_path(fs)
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

func _first_mesh(node: Node) -> Mesh:
	if node is MeshInstance3D and (node as MeshInstance3D).mesh != null:
		return (node as MeshInstance3D).mesh
	for child in node.get_children():
		var found := _first_mesh(child)
		if found != null:
			return found
	return null
