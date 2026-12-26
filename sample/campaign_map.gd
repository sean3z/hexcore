extends Node3D

const MEDIEVAL := "res://assets/kaykit/medieval/"
const DUNGEON := "res://assets/kaykit/dungeon/"
const FOREST := "res://assets/kaykit/forest/"

var landmarks := [
	{"id": "village", "label": "Mothwick", "pos": Vector3(-10.0, 0.0, 6.0)},
	{"id": "mill", "label": "Drowned Mill", "pos": Vector3(-2.0, 0.0, -4.0)},
	{"id": "watch", "label": "Ash Watch", "pos": Vector3(6.0, 0.0, 2.0)},
	{"id": "keep", "label": "Oath Keep", "pos": Vector3(12.0, 0.0, -6.0)},
]

var _cloud_drift := 0.0
var _label_layer: CanvasLayer
var _label_nodes: Array = []
var _cached_house_height := 0.0
const HOUSE_SCALE := 2.2

func _ready() -> void:
	_build_terrain()
	_build_water()
	_build_roads()
	_place_landmarks()
	_place_trees()
	_build_theme_labels()

func _process(delta: float) -> void:
	_cloud_drift += delta * 0.035
	var mat: ShaderMaterial = get_meta("terrain_material", null)
	if mat != null:
		mat.set_shader_parameter("drift", _cloud_drift)
	_place_theme_labels()

func height_at(x: float, z: float) -> float:
	var hills := 2.15 * sin(x * 0.16) + 1.35 * cos(z * 0.13)
	var ridge := 0.72 * sin((x + z) * 0.09)
	var valley := -0.55 * cos((x - z) * 0.18)
	return hills + ridge + valley

func _build_terrain() -> void:
	var st := SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	var verts: Array[Vector3] = []
	var cols := 49
	var rows := 37
	for z in rows:
		for x in cols:
			var wx := float(x) - 24.0
			var wz := float(z) - 18.0
			verts.append(Vector3(wx, height_at(wx, wz), wz))
	for z in rows - 1:
		for x in cols - 1:
			var i := z * cols + x
			var a := verts[i]
			var b := verts[i + 1]
			var c := verts[i + cols]
			var d := verts[i + cols + 1]
			_add_terrain_vertex(st, a)
			_add_terrain_vertex(st, c)
			_add_terrain_vertex(st, b)
			_add_terrain_vertex(st, b)
			_add_terrain_vertex(st, c)
			_add_terrain_vertex(st, d)
	st.generate_normals()
	var built := st.commit()
	var mat := ShaderMaterial.new()
	mat.shader = load("res://shaders/campaign_terrain.gdshader")
	built.surface_set_material(0, mat)
	set_meta("terrain_material", mat)
	var ground := MeshInstance3D.new()
	ground.name = "Terrain"
	ground.mesh = built
	add_child(ground)

func _add_terrain_vertex(st: SurfaceTool, point: Vector3) -> void:
	var grass := Color(0.30, 0.50, 0.22)
	var dirt := Color(0.46, 0.36, 0.20)
	var high := Color(0.38, 0.54, 0.26)
	var t := clampf((point.y + 1.2) / 4.4, 0.0, 1.0)
	var color := grass.lerp(high, t)
	if point.y < -0.35:
		color = color.lerp(dirt, 0.45)
	st.set_color(color)
	st.set_uv(Vector2(point.x * 0.08, point.z * 0.08))
	st.add_vertex(point)

func _build_water() -> void:
	var water := MeshInstance3D.new()
	water.name = "MillPond"
	var mesh := PlaneMesh.new()
	mesh.size = Vector2(7.5, 4.2)
	water.mesh = mesh
	var mat := StandardMaterial3D.new()
	mat.albedo_color = Color(0.18, 0.34, 0.42, 0.82)
	mat.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
	mat.roughness = 0.18
	mat.metallic = 0.08
	water.material_override = mat
	var pond := Vector3(-3.4, 0.0, -6.2)
	pond.y = height_at(pond.x, pond.z) - 0.18
	water.position = pond
	add_child(water)

func _build_roads() -> void:
	var points := [
		Vector3(-10.0, 0.0, 6.0),
		Vector3(-2.0, 0.0, -4.0),
		Vector3(6.0, 0.0, 2.0),
		Vector3(12.0, 0.0, -6.0),
	]
	for i in points.size() - 1:
		_road_segment(points[i], points[i + 1])

func _road_segment(a: Vector3, b: Vector3) -> void:
	var steps := 10
	for i in steps:
		var t0 := float(i) / float(steps)
		var t1 := float(i + 1) / float(steps)
		var p0 := a.lerp(b, t0)
		var p1 := a.lerp(b, t1)
		p0.y = height_at(p0.x, p0.z) + 0.05
		p1.y = height_at(p1.x, p1.z) + 0.05
		var delta := p1 - p0
		var length := Vector2(delta.x, delta.z).length()
		if length < 0.05:
			continue
		var road := MeshInstance3D.new()
		var box := BoxMesh.new()
		box.size = Vector3(1.15, 0.07, length + 0.08)
		road.mesh = box
		var mat := StandardMaterial3D.new()
		mat.albedo_color = Color(0.52, 0.38, 0.20)
		mat.roughness = 0.96
		road.material_override = mat
		road.position = (p0 + p1) * 0.5
		road.rotation.y = atan2(delta.x, delta.z)
		road.rotation.x = -atan2(delta.y, length)
		add_child(road)

func _place_landmarks() -> void:
	_place_village(Vector3(-10.0, 0.0, 6.0))
	_place_mill(Vector3(-2.0, 0.0, -4.0))
	_place_watchtower(Vector3(6.0, 0.0, 2.0))
	_place_keep(Vector3(12.0, 0.0, -6.0))

func _place_village(origin: Vector3) -> void:
	_seat_model(MEDIEVAL + "building_home_a_red.glb", origin + Vector3(-2.2, 0.0, 0.4), HOUSE_SCALE, 20.0)
	_seat_model(MEDIEVAL + "building_home_b_yellow.glb", origin + Vector3(2.4, 0.0, -0.8), HOUSE_SCALE, -25.0)
	_seat_model(MEDIEVAL + "building_tavern_red.glb", origin + Vector3(0.2, 0.0, 2.6), HOUSE_SCALE, 180.0)
	_seat_model(MEDIEVAL + "building_well_blue.glb", origin + Vector3(0.1, 0.0, 0.2), 1.6, 10.0)

func _place_mill(origin: Vector3) -> void:
	_seat_model(MEDIEVAL + "building_blacksmith_green.glb", origin + Vector3(0.4, 0.0, 0.3), HOUSE_SCALE, 200.0)
	_seat_model(MEDIEVAL + "building_home_b_yellow.glb", origin + Vector3(-2.4, 0.0, 1.0), HOUSE_SCALE, 160.0)
	_seat_model(MEDIEVAL + "barrel.glb", origin + Vector3(1.6, 0.0, -0.6), 1.4, 0.0)
	_add_mill_wheel(origin + Vector3(1.5, 0.0, -1.4))

func _place_watchtower(origin: Vector3) -> void:
	var tower := Node3D.new()
	tower.name = "Watchtower"
	tower.position = Vector3(origin.x, height_at(origin.x, origin.z), origin.z)
	add_child(tower)
	_seat_local(tower, DUNGEON + "pillar.gltf.glb", Vector3.ZERO, 1.0, 0.0)
	_seat_local(tower, DUNGEON + "pillar.gltf.glb", Vector3(0.0, 1.0, 0.0), 1.0, 12.0)
	_seat_local(tower, DUNGEON + "banner_brown.gltf.glb", Vector3(0.35, 1.2, 0.0), 1.0, 90.0)
	_seat_local(tower, DUNGEON + "torch_lit.gltf.glb", Vector3(-0.45, 0.0, 0.35), 1.0, 0.0)
	_fit_group_height(tower, _house_height() * 1.15)

func _place_keep(origin: Vector3) -> void:
	_seat_model(MEDIEVAL + "building_church_blue.glb", origin, HOUSE_SCALE, -15.0)
	_seat_model(MEDIEVAL + "fence_wood_straight.glb", origin + Vector3(-2.2, 0.0, 1.8), HOUSE_SCALE, 20.0)
	_seat_model(MEDIEVAL + "fence_wood_straight.glb", origin + Vector3(2.1, 0.0, 1.6), HOUSE_SCALE, -18.0)
	_seat_model(MEDIEVAL + "building_home_a_red.glb", origin + Vector3(-2.4, 0.0, -1.8), HOUSE_SCALE, 40.0)

func _add_mill_wheel(origin: Vector3) -> void:
	var wheel := MeshInstance3D.new()
	wheel.name = "MillWheel"
	var mesh := CylinderMesh.new()
	mesh.top_radius = 0.95
	mesh.bottom_radius = 0.95
	mesh.height = 0.22
	mesh.radial_segments = 12
	wheel.mesh = mesh
	var mat := StandardMaterial3D.new()
	mat.albedo_color = Color(0.38, 0.26, 0.14)
	mat.roughness = 0.88
	wheel.material_override = mat
	var pos := origin
	pos.y = height_at(pos.x, pos.z) + 1.15
	wheel.position = pos
	wheel.rotation_degrees = Vector3(0.0, 0.0, 90.0)
	add_child(wheel)

func _seat_model(path: String, pos: Vector3, scale: float, yaw: float, snap_ground: bool = true) -> Node3D:
	return _seat_model_on(self, path, pos, scale, yaw, snap_ground)

func _seat_model_on(parent: Node3D, path: String, pos: Vector3, scale: float, yaw: float, snap_ground: bool = true) -> Node3D:
	if not ResourceLoader.exists(path):
		return null
	var packed: PackedScene = load(path)
	if packed == null:
		return null
	var node: Node3D = packed.instantiate()
	if snap_ground:
		pos.y = height_at(pos.x, pos.z)
	else:
		pos.y += height_at(pos.x, pos.z)
	node.position = pos
	node.rotation_degrees.y = yaw
	node.scale = Vector3.ONE * scale
	parent.add_child(node)
	return node

func _seat_local(parent: Node3D, path: String, pos: Vector3, scale: float, yaw: float) -> Node3D:
	if not ResourceLoader.exists(path):
		return null
	var packed: PackedScene = load(path)
	if packed == null:
		return null
	var node: Node3D = packed.instantiate()
	node.position = pos
	node.rotation_degrees.y = yaw
	node.scale = Vector3.ONE * scale
	parent.add_child(node)
	return node

func _house_height() -> float:
	if _cached_house_height > 0.05:
		return _cached_house_height
	var sample := _seat_model(MEDIEVAL + "building_home_a_red.glb", Vector3(0.0, -40.0, 0.0), HOUSE_SCALE, 0.0, false)
	if sample == null:
		_cached_house_height = 2.4
		return _cached_house_height
	_cached_house_height = maxf(_node_height(sample), 1.6)
	sample.queue_free()
	return _cached_house_height

func _node_height(node: Node3D) -> float:
	var boxes: Array[AABB] = []
	_collect_aabb(node, boxes)
	if boxes.is_empty():
		return 0.0
	var merged := boxes[0]
	for i in range(1, boxes.size()):
		merged = merged.merge(boxes[i])
	return merged.size.y

func _collect_aabb(node: Node, boxes: Array[AABB]) -> void:
	if node is MeshInstance3D:
		var mesh := node as MeshInstance3D
		if mesh.mesh != null:
			boxes.append(mesh.global_transform * mesh.get_aabb())
	for child in node.get_children():
		_collect_aabb(child, boxes)

func _fit_group_height(group: Node3D, target_height: float) -> void:
	var height := _node_height(group)
	if height <= 0.05 or target_height <= 0.05:
		return
	group.scale = Vector3.ONE * (target_height / height)

func _build_theme_labels() -> void:
	_label_layer = CanvasLayer.new()
	_label_layer.name = "CampaignMapLabels"
	_label_layer.layer = 20
	add_child(_label_layer)
	var theme_res: Theme = load("res://ui/hexcore_theme.tres")
	for entry in landmarks:
		var panel := PanelContainer.new()
		panel.theme = theme_res
		panel.theme_type_variation = &"OpaquePanel"
		panel.mouse_filter = Control.MOUSE_FILTER_IGNORE
		var caption := Label.new()
		caption.theme = theme_res
		caption.theme_type_variation = &"BannerLabel"
		caption.text = str(entry.get("label", ""))
		caption.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
		panel.add_child(caption)
		_label_layer.add_child(panel)
		_label_nodes.append({
			"panel": panel,
			"world": Vector3(float(entry.get("pos", Vector3.ZERO).x), 0.0, float(entry.get("pos", Vector3.ZERO).z)),
		})
	_place_theme_labels()

func _place_theme_labels() -> void:
	if _label_layer == null:
		return
	var camera := get_viewport().get_camera_3d()
	if camera == null:
		return
	var view := get_viewport().get_visible_rect().size
	for item in _label_nodes:
		var panel: PanelContainer = item.get("panel")
		var world: Vector3 = item.get("world")
		world.y = height_at(world.x, world.z) + _house_height() + 0.55
		if camera.is_position_behind(world):
			panel.visible = false
			continue
		var screen := camera.unproject_position(world)
		panel.visible = true
		panel.reset_size()
		var size := panel.get_combined_minimum_size()
		if size.x < 8.0:
			size = Vector2(120.0, 32.0)
		panel.position = Vector2(
			clampf(screen.x - size.x * 0.5, 8.0, view.x - size.x - 8.0),
			clampf(screen.y - size.y - 6.0, 8.0, view.y - size.y - 8.0)
		)

func _place_trees() -> void:
	var paths := [
		FOREST + "tree_1_a_color1.glb",
		FOREST + "tree_2_a_color1.glb",
		FOREST + "tree_3_a_color1.glb",
		FOREST + "tree_4_a_color1.glb",
	]
	var spots := [
		Vector3(-16, 0, -8), Vector3(-14, 0, 10), Vector3(-7, 0, 11),
		Vector3(1, 0, 10), Vector3(15, 0, 5), Vector3(16, 0, -9),
		Vector3(8, 0, -11), Vector3(-18, 0, 2), Vector3(3, 0, -12),
		Vector3(-5, 0, -10), Vector3(18, 0, 1), Vector3(-12, 0, -2),
	]
	for i in spots.size():
		var path: String = paths[i % paths.size()]
		if not ResourceLoader.exists(path):
			continue
		var packed: PackedScene = load(path)
		if packed == null:
			continue
		var node: Node3D = packed.instantiate()
		var spot: Vector3 = spots[i]
		spot.y = height_at(spot.x, spot.z)
		node.position = spot
		node.rotation_degrees.y = float((i * 41) % 360)
		node.scale = Vector3.ONE * (0.85 + float(i % 3) * 0.08)
		add_child(node)
