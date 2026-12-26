extends Node3D

const MEDIEVAL := "res://assets/kaykit/medieval/"
const DUNGEON := "res://assets/kaykit/dungeon/"
const FOREST := "res://assets/kaykit/forest/"
const MAP_DIR := "res://campaign_map/"

var landmarks: Array = []
var _cloud_drift := 0.0
var _label_layer: CanvasLayer
var _label_nodes: Array = []
var _character_height := 2.47
var _layout: Dictionary = {}

func _ready() -> void:
	_layout = _load_map()
	_character_height = _measure_character_height(str(_layout.get("character_model", "res://assets/kaykit/adventurers/Knight.glb")))
	_build_terrain()
	_build_terrain_falloff()
	_build_river()
	_build_millrace()
	_build_bridge()
	_build_fields()
	_build_roads()
	_place_areas()
	_place_party()
	_place_trees()
	_build_theme_labels()

func _process(delta: float) -> void:
	_cloud_drift += delta * 0.035
	var mat: ShaderMaterial = get_meta("terrain_material", null)
	if mat != null:
		mat.set_shader_parameter("drift", _cloud_drift)
	_place_theme_labels()
	apply_map_atmosphere(get_viewport().get_camera_3d())

func apply_map_atmosphere(camera: Camera3D) -> void:
	if camera == null:
		return
	camera.attributes = null
	var env := _world_environment()
	if env == null:
		return
	var focus := Vector3(2.0, 0.0, 0.0)
	var dist := camera.global_position.distance_to(focus)
	env.fog_enabled = true
	env.fog_mode = Environment.FOG_MODE_DEPTH
	env.fog_depth_begin = dist + 26.0
	env.fog_depth_end = dist + 64.0
	env.fog_depth_curve = 0.9
	env.fog_density = 1.0
	env.fog_height_density = 0.0
	env.fog_aerial_perspective = 0.0
	env.fog_light_color = Color(0.58, 0.66, 0.74)
	env.fog_sun_scatter = 0.0

func _world_environment() -> Environment:
	var parent := get_parent()
	if parent == null:
		return null
	for child in parent.get_children():
		if child is WorldEnvironment:
			return (child as WorldEnvironment).environment
	return null

func height_at(x: float, z: float) -> float:
	var hills := 1.55 * sin(x * 0.14) + 1.05 * cos(z * 0.12)
	var ridge := 0.55 * sin((x + z) * 0.08)
	var valley := -0.40 * cos((x - z) * 0.16)
	var height := hills + ridge + valley
	height += _hill_bump(x, z, 18.5, 14.2, 6.5)
	height += _hill_bump(x, z, 34.0, -12.0, 8.0)
	height -= _river_cut(x, z)
	return height

func _hill_bump(x: float, z: float, cx: float, cz: float, radius: float) -> float:
	var dist := Vector2(x - cx, z - cz).length()
	if dist >= radius:
		return 0.0
	var t := 1.0 - dist / radius
	return 1.8 * t * t

func _river_cut(x: float, z: float) -> float:
	var river: Dictionary = _layout.get("river", {})
	var points: Array = river.get("points", [])
	if points.size() < 2:
		return 0.0
	var width := float(river.get("width", 2.2))
	var best := 999.0
	for i in range(points.size() - 1):
		best = minf(best, _dist_to_segment(Vector2(x, z), _point2(points[i]), _point2(points[i + 1])))
	if best >= width:
		return 0.0
	var t := 1.0 - best / width
	return 0.85 * t * t

func _dist_to_segment(p: Vector2, a: Vector2, b: Vector2) -> float:
	var ab := b - a
	var denom := ab.length_squared()
	if denom <= 0.0001:
		return p.distance_to(a)
	var t := clampf((p - a).dot(ab) / denom, 0.0, 1.0)
	return p.distance_to(a + ab * t)

func _point2(value: Variant) -> Vector2:
	if typeof(value) == TYPE_DICTIONARY:
		return Vector2(float(value.get("x", 0.0)), float(value.get("z", 0.0)))
	return Vector2.ZERO

func _build_terrain() -> void:
	var st := SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	var verts: Array[Vector3] = []
	var cols := 89
	var rows := 69
	for z in rows:
		for x in cols:
			var wx := float(x) - 44.0
			var wz := float(z) - 34.0
			verts.append(Vector3(wx, height_at(wx, wz), wz))
	for z in rows - 1:
		for x in cols - 1:
			var i := z * cols + x
			_add_terrain_vertex(st, verts[i])
			_add_terrain_vertex(st, verts[i + cols])
			_add_terrain_vertex(st, verts[i + 1])
			_add_terrain_vertex(st, verts[i + 1])
			_add_terrain_vertex(st, verts[i + cols])
			_add_terrain_vertex(st, verts[i + cols + 1])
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

func _build_terrain_falloff() -> void:
	var half_w := 44.0
	var half_d := 34.0
	var drop := 11.0
	var out := 16.0
	var st := SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	_add_falloff_edge(st, Vector3(-half_w, 0.0, -half_d), Vector3(half_w, 0.0, -half_d), Vector3(0.0, 0.0, -1.0), drop, out)
	_add_falloff_edge(st, Vector3(half_w, 0.0, half_d), Vector3(-half_w, 0.0, half_d), Vector3(0.0, 0.0, 1.0), drop, out)
	_add_falloff_edge(st, Vector3(-half_w, 0.0, half_d), Vector3(-half_w, 0.0, -half_d), Vector3(-1.0, 0.0, 0.0), drop, out)
	_add_falloff_edge(st, Vector3(half_w, 0.0, -half_d), Vector3(half_w, 0.0, half_d), Vector3(1.0, 0.0, 0.0), drop, out)
	st.generate_normals()
	var mesh := st.commit()
	var mat := StandardMaterial3D.new()
	mat.albedo_color = Color(0.34, 0.30, 0.22)
	mat.roughness = 1.0
	mat.cull_mode = BaseMaterial3D.CULL_DISABLED
	mesh.surface_set_material(0, mat)
	var skirt := MeshInstance3D.new()
	skirt.name = "TerrainFalloff"
	skirt.mesh = mesh
	add_child(skirt)
	var apron := MeshInstance3D.new()
	apron.name = "TerrainApron"
	var box := BoxMesh.new()
	box.size = Vector3(half_w * 2.0 + out * 2.0, 1.2, half_d * 2.0 + out * 2.0)
	apron.mesh = box
	var apron_mat := StandardMaterial3D.new()
	apron_mat.albedo_color = Color(0.27, 0.31, 0.24)
	apron_mat.roughness = 1.0
	apron.material_override = apron_mat
	apron.position = Vector3(0.0, -drop - 0.4, 0.0)
	add_child(apron)
	var horizon := MeshInstance3D.new()
	horizon.name = "HorizonGround"
	var plane := PlaneMesh.new()
	plane.size = Vector2(260.0, 220.0)
	horizon.mesh = plane
	var horizon_mat := StandardMaterial3D.new()
	horizon_mat.albedo_color = Color(0.58, 0.54, 0.44)
	horizon_mat.roughness = 1.0
	horizon.material_override = horizon_mat
	horizon.position = Vector3(0.0, -drop - 1.1, 0.0)
	add_child(horizon)

func _add_falloff_edge(st: SurfaceTool, a: Vector3, b: Vector3, outward: Vector3, drop: float, out: float) -> void:
	var steps := 28
	for i in steps:
		var t0 := float(i) / float(steps)
		var t1 := float(i + 1) / float(steps)
		var p0 := a.lerp(b, t0)
		var p1 := a.lerp(b, t1)
		p0.y = height_at(p0.x, p0.z)
		p1.y = height_at(p1.x, p1.z)
		var o0 := p0 + outward * out + Vector3(0.0, -drop, 0.0)
		var o1 := p1 + outward * out + Vector3(0.0, -drop, 0.0)
		st.add_vertex(p0)
		st.add_vertex(o0)
		st.add_vertex(p1)
		st.add_vertex(p1)
		st.add_vertex(o0)
		st.add_vertex(o1)

func _add_terrain_vertex(st: SurfaceTool, point: Vector3) -> void:
	st.set_uv(Vector2(point.x * 0.08, point.z * 0.08))
	st.add_vertex(point)

func _build_river() -> void:
	_build_watercourse(_layout.get("river", {}), 5.2, Color(0.14, 0.36, 0.46, 0.96))

func _build_millrace() -> void:
	_build_watercourse(_layout.get("millrace", {}), 1.5, Color(0.18, 0.34, 0.42, 0.90))

func _build_bridge() -> void:
	var deck := MeshInstance3D.new()
	deck.name = "RiverBridge"
	var box := BoxMesh.new()
	box.size = Vector3(3.2, 0.36, 9.0)
	deck.mesh = box
	var mat := StandardMaterial3D.new()
	mat.albedo_color = Color(0.40, 0.30, 0.20)
	mat.roughness = 0.9
	deck.material_override = mat
	var x := -3.6
	var z := -6.4
	deck.position = Vector3(x, height_at(x, z) + 0.72, z)
	deck.rotation_degrees.y = 34.0
	add_child(deck)
	for side in [-1.3, 1.3]:
		var rail := MeshInstance3D.new()
		var rail_mesh := BoxMesh.new()
		rail_mesh.size = Vector3(0.18, 0.62, 9.0)
		rail.mesh = rail_mesh
		rail.material_override = mat
		rail.position = Vector3(side, 0.4, 0.0)
		deck.add_child(rail)

func _build_watercourse(course: Dictionary, fallback_width: float, color: Color) -> void:
	var raw: Array = course.get("points", [])
	if raw.size() < 2:
		return
	var width := float(course.get("width", fallback_width))
	var samples := _smooth_course(raw)
	var st := SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	for i in range(samples.size() - 1):
		var a := samples[i]
		var b := samples[i + 1]
		var tangent_a := _sample_tangent(samples, i)
		var tangent_b := _sample_tangent(samples, i + 1)
		var side_a := Vector2(-tangent_a.y, tangent_a.x) * width * 0.5
		var side_b := Vector2(-tangent_b.y, tangent_b.x) * width * 0.5
		var a_l := a + side_a
		var a_r := a - side_a
		var b_l := b + side_b
		var b_r := b - side_b
		_add_water_vertex(st, a_l, a)
		_add_water_vertex(st, b_l, b)
		_add_water_vertex(st, a_r, a)
		_add_water_vertex(st, a_r, a)
		_add_water_vertex(st, b_l, b)
		_add_water_vertex(st, b_r, b)
	st.generate_normals()
	var mesh := st.commit()
	var mat := StandardMaterial3D.new()
	mat.albedo_color = Color(color.r, color.g, color.b, 1.0)
	mat.roughness = 0.12
	mat.metallic = 0.08
	mat.cull_mode = BaseMaterial3D.CULL_DISABLED
	mesh.surface_set_material(0, mat)
	var water := MeshInstance3D.new()
	water.name = "Stream"
	water.mesh = mesh
	add_child(water)

func _smooth_course(raw: Array) -> Array[Vector2]:
	var points: Array[Vector2] = []
	for item in raw:
		points.append(_point2(item))
	var samples: Array[Vector2] = []
	if points.size() < 2:
		return samples
	for i in range(points.size() - 1):
		var p0 := points[maxi(i - 1, 0)]
		var p1 := points[i]
		var p2 := points[i + 1]
		var p3 := points[mini(i + 2, points.size() - 1)]
		var steps := maxi(8, int(p1.distance_to(p2) / 0.7))
		for step in steps:
			var t := float(step) / float(steps)
			samples.append(_catmull(p0, p1, p2, p3, t))
	samples.append(points[points.size() - 1])
	return samples

func _catmull(p0: Vector2, p1: Vector2, p2: Vector2, p3: Vector2, t: float) -> Vector2:
	var t2 := t * t
	var t3 := t2 * t
	return 0.5 * ((2.0 * p1) + (-p0 + p2) * t + (2.0 * p0 - 5.0 * p1 + 4.0 * p2 - p3) * t2 + (-p0 + 3.0 * p1 - 3.0 * p2 + p3) * t3)

func _sample_tangent(samples: Array[Vector2], index: int) -> Vector2:
	var prev := samples[maxi(index - 1, 0)]
	var next := samples[mini(index + 1, samples.size() - 1)]
	var tangent := next - prev
	if tangent.length() < 0.001:
		return Vector2.RIGHT
	return tangent.normalized()

func _add_water_vertex(st: SurfaceTool, point: Vector2, center: Vector2) -> void:
	var water_y := height_at(center.x, center.y) + 0.28
	st.add_vertex(Vector3(point.x, water_y, point.y))

func _build_fields() -> void:
	for field in _layout.get("fields", []):
		var patch := MeshInstance3D.new()
		var box := BoxMesh.new()
		box.size = Vector3(float(field.get("w", 2.4)), 0.05, float(field.get("d", 1.6)))
		patch.mesh = box
		var mat := StandardMaterial3D.new()
		mat.albedo_color = Color(0.36, 0.35, 0.28)
		mat.roughness = 0.95
		patch.material_override = mat
		var x := float(field.get("x", 0.0))
		var z := float(field.get("z", 0.0))
		patch.position = Vector3(x, height_at(x, z) + 0.04, z)
		patch.rotation_degrees.y = float(field.get("yaw", 0.0))
		add_child(patch)

func _build_roads() -> void:
	for road in _layout.get("roads", []):
		var points: Array = road.get("points", [])
		for i in range(points.size() - 1):
			_road_segment(_point2(points[i]), _point2(points[i + 1]))

func _road_segment(a: Vector2, b: Vector2) -> void:
	var steps := 8
	for i in steps:
		var t0 := float(i) / float(steps)
		var t1 := float(i + 1) / float(steps)
		var p0 := a.lerp(b, t0)
		var p1 := a.lerp(b, t1)
		var y0 := height_at(p0.x, p0.y) + 0.05
		var y1 := height_at(p1.x, p1.y) + 0.05
		var delta := Vector3(p1.x - p0.x, y1 - y0, p1.y - p0.y)
		var length := Vector2(delta.x, delta.z).length()
		if length < 0.05:
			continue
		var road := MeshInstance3D.new()
		var box := BoxMesh.new()
		box.size = Vector3(1.35, 0.06, length + 0.08)
		road.mesh = box
		var mat := StandardMaterial3D.new()
		mat.albedo_color = Color(0.33, 0.31, 0.28)
		mat.roughness = 0.96
		road.material_override = mat
		road.position = Vector3((p0.x + p1.x) * 0.5, (y0 + y1) * 0.5, (p0.y + p1.y) * 0.5)
		road.rotation.y = atan2(delta.x, delta.z)
		road.rotation.x = -atan2(delta.y, length)
		add_child(road)

func _place_areas() -> void:
	landmarks.clear()
	for area in _layout.get("loaded_areas", []):
		var origin := Vector3(float(area.get("x", 0.0)), 0.0, float(area.get("z", 0.0)))
		var yaw := float(area.get("yaw", 0.0))
		var label_pos := origin
		if str(area.get("id", "")) == "ash_watch":
			label_pos = _ash_watch_label_pos(origin, yaw, area)
		var lift := _character_height * 4.2
		if str(area.get("id", "")) == "ash_watch":
			lift = _character_height * 3.55
		landmarks.append({"id": str(area.get("id", "")), "label": str(area.get("name", "")), "pos": label_pos, "lift": lift})
		for prop in area.get("props", []):
			_place_prop(origin, yaw, prop)

func _ash_watch_label_pos(origin: Vector3, area_yaw: float, area: Dictionary) -> Vector3:
	var tower := Vector3.ZERO
	var palisade := Vector3.ZERO
	var palisade_count := 0
	for prop in area.get("props", []):
		var local := Vector3(float(prop.get("x", 0.0)), 0.0, float(prop.get("z", 0.0)))
		var world := origin + local.rotated(Vector3.UP, deg_to_rad(area_yaw))
		var id := str(prop.get("id", ""))
		if id.begins_with("tower"):
			tower = world
		elif id.begins_with("palisade"):
			palisade += world
			palisade_count += 1
	if tower != Vector3.ZERO:
		return tower + Vector3(-1.6, 0.0, 0.8).rotated(Vector3.UP, deg_to_rad(area_yaw))
	if palisade_count > 0:
		return palisade / float(palisade_count)
	return origin

func _place_prop(origin: Vector3, area_yaw: float, prop: Dictionary) -> void:
	var local := Vector3(float(prop.get("x", 0.0)), 0.0, float(prop.get("z", 0.0)))
	var rotated := local.rotated(Vector3.UP, deg_to_rad(area_yaw))
	var world := origin + rotated
	var path := _model_path(str(prop.get("model", "")))
	var role := str(prop.get("role", "prop"))
	var model := str(prop.get("model", ""))
	if model in ["barrel", "crate_a_small", "crate_a_big", "sack"]:
		return
	if model == "building_well_blue":
		role = "well"
	var yaw := area_yaw + float(prop.get("yaw", 0.0))
	var node := _seat_model(path, world, 1.0, yaw)
	if node == null:
		return
	node.name = str(prop.get("id", "Prop"))
	var native := _node_height(node)
	var scale := _scale_for_role(role, native)
	node.scale = Vector3.ONE * scale
	_ground_node(node, world)
	_clamp_prop_size(node, role)
	_ground_node(node, world)

func _clamp_prop_size(node: Node3D, role: String) -> void:
	var boxes: Array[AABB] = []
	_collect_aabb(node, boxes)
	if boxes.is_empty():
		return
	var merged := boxes[0]
	for i in range(1, boxes.size()):
		merged = merged.merge(boxes[i])
	var longest := maxf(merged.size.x, maxf(merged.size.y, merged.size.z))
	var cap := 0.0
	match role:
		"well":
			cap = _character_height
		"barrel", "crate", "sack":
			cap = _character_height * 0.48
		_:
			return
	if longest > cap and longest > 0.05:
		node.scale *= cap / longest

func _place_party() -> void:
	var party: Dictionary = _layout.get("party", {})
	if party.is_empty():
		return
	var path := str(party.get("model", _layout.get("character_model", "")))
	var world := Vector3(float(party.get("x", 0.0)), 0.0, float(party.get("z", 0.0)))
	var node := _seat_model(path, world, 1.0, float(party.get("yaw", 0.0)))
	if node != null:
		node.name = "PartyToken"
		_ground_node(node, world)

func _scale_for_role(role: String, native_height: float) -> float:
	if native_height <= 0.05:
		return 1.0
	var target := _character_height
	match role:
		"house_2", "inn", "chapel":
			target = _character_height * 3.0
		"house_1", "mill", "market":
			target = _character_height * 1.2 / 0.46
		"well":
			target = _character_height * 1.05
		"tower":
			target = _character_height * 2.7
		"wall", "gate":
			target = _character_height * 1.85
		"fence":
			target = _character_height * 0.72
		"bridge":
			return 1.8
		"party":
			target = _character_height
		"barrel", "crate", "sack":
			target = _character_height * 0.42
		_:
			target = _character_height * 0.38
	return target / native_height

func _measure_character_height(path: String) -> float:
	var node := _seat_model(path, Vector3(0.0, -50.0, 0.0), 1.0, 0.0, false)
	if node == null:
		return 2.47
	_ground_node(node, Vector3(0.0, -50.0, 0.0))
	var height := _node_height(node)
	node.queue_free()
	return maxf(height, 1.5)

func _model_path(model: String) -> String:
	if model.begins_with("res://"):
		return model
	var medieval := {
		"building_home_a_red": true, "building_home_b_yellow": true, "building_tavern_red": true,
		"building_church_blue": true, "building_blacksmith_green": true, "building_market_yellow": true,
		"building_well_blue": true, "fence_wood_straight": true, "fence_wood_straight_gate": true,
		"barrel": true, "crate_a_small": true, "crate_a_big": true, "sack": true, "tent": true,
	}
	if medieval.has(model):
		return MEDIEVAL + model + ".glb"
	if model == "wall_doorway" or model == "chest" or model == "floor_wood_large":
		if model == "floor_wood_large":
			return DUNGEON + "floor_wood_large.gltf.glb"
		return DUNGEON + model + ".glb"
	return DUNGEON + model + ".gltf.glb"

func _seat_model(path: String, pos: Vector3, scale: float, yaw: float, snap_ground: bool = true) -> Node3D:
	if path == "" or not ResourceLoader.exists(path):
		return null
	var packed: PackedScene = load(path)
	if packed == null:
		return null
	var node: Node3D = packed.instantiate()
	if snap_ground:
		pos.y = height_at(pos.x, pos.z)
	node.position = pos
	node.rotation_degrees.y = yaw
	node.scale = Vector3.ONE * scale
	add_child(node)
	return node

func _ground_node(node: Node3D, world: Vector3) -> void:
	var boxes: Array[AABB] = []
	_collect_aabb(node, boxes)
	if boxes.is_empty():
		return
	var merged := boxes[0]
	for i in range(1, boxes.size()):
		merged = merged.merge(boxes[i])
	var ground_y := world.y if world.y <= -40.0 else height_at(world.x, world.z)
	node.position.y += ground_y - merged.position.y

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
			"lift": float(entry.get("lift", _character_height * 4.2)),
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
		world.y = height_at(world.x, world.z) + float(item.get("lift", _character_height * 4.2))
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
	var spots: Array = _layout.get("trees", [])
	for i in spots.size():
		var path: String = paths[i % paths.size()]
		if not ResourceLoader.exists(path):
			continue
		var packed: PackedScene = load(path)
		if packed == null:
			continue
		var node: Node3D = packed.instantiate()
		var spot := _point2(spots[i])
		node.position = Vector3(spot.x, height_at(spot.x, spot.y), spot.y)
		node.rotation_degrees.y = float((i * 41) % 360)
		add_child(node)
		var native := _node_height(node)
		var tree_scale := 1.0
		if native > 0.05:
			tree_scale = (_character_height * 1.55) / native
		node.scale = Vector3.ONE * tree_scale
		node.position.y = height_at(spot.x, spot.y)

func party_anchor() -> Vector3:
	var party: Dictionary = _layout.get("party", {})
	var x := float(party.get("x", -13.6))
	var z := float(party.get("z", 9.4))
	return Vector3(x, height_at(x, z), z)

func _load_map() -> Dictionary:
	var root := _parse_yaml_file(MAP_DIR + "map.yaml")
	var areas: Array = []
	for file_name in root.get("areas", []):
		areas.append(_parse_yaml_file(MAP_DIR + str(file_name)))
	root["loaded_areas"] = areas
	return root

func _parse_yaml_file(path: String) -> Dictionary:
	var resolved := path
	if not FileAccess.file_exists(resolved):
		resolved = ProjectSettings.globalize_path(path)
	if not FileAccess.file_exists(resolved):
		return {}
	return _parse_yaml(FileAccess.get_file_as_string(resolved))

func _parse_yaml(text: String) -> Dictionary:
	var lines: Array[String] = []
	for raw in text.split("\n"):
		var stripped := raw
		var hash := stripped.find("#")
		if hash >= 0:
			stripped = stripped.substr(0, hash)
		if stripped.strip_edges() == "":
			continue
		lines.append(stripped.rstrip("\r"))
	var parsed: Variant = _parse_block(lines, 0, 0)[0]
	if typeof(parsed) == TYPE_DICTIONARY:
		return parsed
	return {}

func _indent_of(line: String) -> int:
	var n := 0
	while n < line.length() and line[n] == " ":
		n += 1
	return n

func _parse_block(lines: Array[String], index: int, indent: int) -> Array:
	if index >= lines.size():
		return [{}, index]
	var line := lines[index]
	var trimmed := line.strip_edges()
	if trimmed.begins_with("- "):
		return _parse_list(lines, index, indent)
	return _parse_map(lines, index, indent)

func _parse_map(lines: Array[String], index: int, indent: int) -> Array:
	var out := {}
	while index < lines.size():
		var line := lines[index]
		var current := _indent_of(line)
		if current < indent:
			break
		if current > indent:
			break
		var trimmed := line.strip_edges()
		if trimmed.begins_with("- "):
			break
		var colon := trimmed.find(":")
		if colon < 0:
			index += 1
			continue
		var key := trimmed.substr(0, colon).strip_edges()
		var rest := trimmed.substr(colon + 1).strip_edges()
		index += 1
		if rest != "":
			out[key] = _parse_scalar(rest)
			continue
		if index < lines.size() and _indent_of(lines[index]) > current:
			var nested: Array = _parse_block(lines, index, _indent_of(lines[index]))
			out[key] = nested[0]
			index = int(nested[1])
		else:
			out[key] = {}
	return [out, index]

func _parse_list(lines: Array[String], index: int, indent: int) -> Array:
	var out: Array = []
	while index < lines.size():
		var line := lines[index]
		var current := _indent_of(line)
		if current < indent:
			break
		var trimmed := line.strip_edges()
		if not trimmed.begins_with("- "):
			break
		var rest := trimmed.substr(2).strip_edges()
		index += 1
		if rest.begins_with("{") and rest.ends_with("}"):
			out.append(_parse_inline_map(rest))
			continue
		if rest.contains(":") and not rest.begins_with("{"):
			var item := {}
			var colon := rest.find(":")
			item[rest.substr(0, colon).strip_edges()] = _parse_scalar(rest.substr(colon + 1).strip_edges())
			if index < lines.size() and _indent_of(lines[index]) > current:
				var nested: Array = _parse_map(lines, index, _indent_of(lines[index]))
				for key in nested[0].keys():
					item[key] = nested[0][key]
				index = int(nested[1])
			out.append(item)
			continue
		if rest != "":
			out.append(_parse_scalar(rest))
			continue
		if index < lines.size() and _indent_of(lines[index]) > current:
			var nested_block: Array = _parse_block(lines, index, _indent_of(lines[index]))
			out.append(nested_block[0])
			index = int(nested_block[1])
	return [out, index]

func _parse_inline_map(text: String) -> Dictionary:
	var inner := text.substr(1, text.length() - 2)
	var out := {}
	for part in inner.split(","):
		var piece := part.strip_edges()
		var colon := piece.find(":")
		if colon < 0:
			continue
		out[piece.substr(0, colon).strip_edges()] = _parse_scalar(piece.substr(colon + 1).strip_edges())
	return out

func _parse_scalar(text: String) -> Variant:
	var value := text.strip_edges()
	if value.begins_with("\"") and value.ends_with("\"") and value.length() >= 2:
		return value.substr(1, value.length() - 2)
	if value == "true":
		return true
	if value == "false":
		return false
	if value.is_valid_int():
		return int(value)
	if value.is_valid_float():
		return float(value)
	return value
