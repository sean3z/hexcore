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

func _ready() -> void:
	_build_terrain()
	_build_water()
	_build_roads()
	_place_landmarks()
	_place_trees()

func _process(delta: float) -> void:
	_cloud_drift += delta * 0.035
	var mat: ShaderMaterial = get_meta("terrain_material", null)
	if mat != null:
		mat.set_shader_parameter("drift", _cloud_drift)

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
	for entry in landmarks:
		_add_label(str(entry.get("label", "")), entry.get("pos", Vector3.ZERO))

func _place_village(origin: Vector3) -> void:
	_seat_model(MEDIEVAL + "building_home_a_red.glb", origin + Vector3(-2.2, 0.0, 0.4), 2.3, 20.0)
	_seat_model(MEDIEVAL + "building_home_b_yellow.glb", origin + Vector3(2.4, 0.0, -0.8), 2.2, -25.0)
	_seat_model(MEDIEVAL + "building_tavern_red.glb", origin + Vector3(0.2, 0.0, 2.6), 2.1, 180.0)
	_seat_model(MEDIEVAL + "building_well_blue.glb", origin + Vector3(0.1, 0.0, 0.2), 1.7, 10.0)

func _place_mill(origin: Vector3) -> void:
	_seat_model(MEDIEVAL + "building_blacksmith_green.glb", origin + Vector3(0.4, 0.0, 0.3), 2.4, 200.0)
	_seat_model(MEDIEVAL + "building_home_b_yellow.glb", origin + Vector3(-2.6, 0.0, 1.0), 1.8, 160.0)
	_seat_model(MEDIEVAL + "barrel.glb", origin + Vector3(1.8, 0.0, -0.6), 1.6, 0.0)
	_add_mill_wheel(origin + Vector3(1.6, 0.0, -1.5))

func _place_watchtower(origin: Vector3) -> void:
	_seat_model(DUNGEON + "pillar.gltf.glb", origin, 1.55, 0.0)
	_seat_model(DUNGEON + "pillar.gltf.glb", origin + Vector3(0.0, 2.2, 0.0), 1.4, 12.0, false)
	_seat_model(DUNGEON + "column.gltf.glb", origin + Vector3(0.0, 4.3, 0.0), 1.15, 0.0, false)
	_seat_model(DUNGEON + "banner_brown.gltf.glb", origin + Vector3(0.85, 3.1, 0.0), 1.15, 90.0, false)
	_seat_model(DUNGEON + "torch_lit.gltf.glb", origin + Vector3(-1.0, 0.0, 0.8), 1.15, 0.0)

func _place_keep(origin: Vector3) -> void:
	_seat_model(MEDIEVAL + "building_church_blue.glb", origin, 2.5, -15.0)
	_seat_model(MEDIEVAL + "fence_wood_straight.glb", origin + Vector3(-2.8, 0.0, 2.2), 1.8, 20.0)
	_seat_model(MEDIEVAL + "fence_wood_straight.glb", origin + Vector3(2.6, 0.0, 2.0), 1.8, -18.0)
	_seat_model(MEDIEVAL + "building_home_a_red.glb", origin + Vector3(-2.8, 0.0, -2.0), 1.6, 40.0)

func _add_mill_wheel(origin: Vector3) -> void:
	var wheel := MeshInstance3D.new()
	wheel.name = "MillWheel"
	var mesh := CylinderMesh.new()
	mesh.top_radius = 1.35
	mesh.bottom_radius = 1.35
	mesh.height = 0.28
	mesh.radial_segments = 12
	wheel.mesh = mesh
	var mat := StandardMaterial3D.new()
	mat.albedo_color = Color(0.38, 0.26, 0.14)
	mat.roughness = 0.88
	wheel.material_override = mat
	var pos := origin
	pos.y = height_at(pos.x, pos.z) + 1.45
	wheel.position = pos
	wheel.rotation_degrees = Vector3(0.0, 0.0, 90.0)
	add_child(wheel)

func _seat_model(path: String, pos: Vector3, scale: float, yaw: float, snap_ground: bool = true) -> void:
	if not ResourceLoader.exists(path):
		return
	var packed: PackedScene = load(path)
	if packed == null:
		return
	var node: Node3D = packed.instantiate()
	if snap_ground:
		pos.y = height_at(pos.x, pos.z)
	else:
		pos.y += height_at(pos.x, pos.z)
	node.position = pos
	node.rotation_degrees.y = yaw
	node.scale = Vector3.ONE * scale
	add_child(node)

func _add_label(text: String, pos: Vector3) -> void:
	var label := Label3D.new()
	label.text = text
	label.font_size = 72
	label.modulate = Color(1.0, 0.94, 0.78)
	label.outline_modulate = Color(0.06, 0.05, 0.03)
	label.outline_size = 14
	label.billboard = BaseMaterial3D.BILLBOARD_ENABLED
	label.position = Vector3(pos.x, height_at(pos.x, pos.z) + 5.2, pos.z)
	add_child(label)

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
