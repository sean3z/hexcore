extends Node

const YAML := preload("res://ui/yaml_config.gd")
const CONFIG_PATH := "res://ui/graphics.yaml"

var host: Node3D
var config: Dictionary = {}
var chunks: Array = []
var last_shadow_ms := 0
var last_chunk_ms := 0
var overlay: CanvasLayer
var overlay_label: Label
var overlay_visible := false
var fps_window: Array = []
var fps_window_started_ms := 0
var logged_adapter := false
var blob_mesh: Mesh
var blob_material: StandardMaterial3D

func setup(owner_host: Node3D) -> void:
	host = owner_host
	config = YAML.load_map(CONFIG_PATH)
	var cfg := ConfigFile.new()
	if cfg.load("user://hexcore_settings.cfg") == OK and cfg.has_section_key("settings", "quality"):
		var index := int(cfg.get_value("settings", "quality"))
		config["quality"] = "low" if index <= 0 else ("high" if index >= 2 else "medium")
	_ensure_blob_resources()
	_apply_project_defaults()
	_ensure_overlay()
	_log_startup()

func quality_name() -> String:
	return str(config.get("quality", "medium"))

func shadow_budget() -> int:
	return maxi(0, YAML.as_int(config, "shadow_light_budget", 3, 0, 16))

func on_area_built(board: Node, lights_root: Node) -> void:
	chunks.clear()
	if board != null:
		_prepare_static_tree(board)
		_chunk_tree(board)
		for child_name in ["Dressing", "InnDressing", "UpstairsDressing", "Props", "Floors", "Walls"]:
			var branch := board.find_child(child_name, true, false)
			if branch != null:
				_chunk_tree(branch)
		_add_wall_occluders(board)
	if lights_root != null:
		_prepare_lights(lights_root)
		_chunk_tree(lights_root)
	_apply_shadow_budget(true)
	_dress_look_pass(board, lights_root)
	_update_chunks(true)
	_log_area()

var focus_point := Vector3.ZERO

func tick(camera: Camera3D, party_origin: Vector3, look_at: Vector3 = Vector3.ZERO) -> void:
	if host == null:
		return
	focus_point = look_at
	if focus_point == Vector3.ZERO:
		focus_point = party_origin
	var now := Time.get_ticks_msec()
	if now - last_shadow_ms >= YAML.as_int(config, "shadow_reeval_ms", 280, 50, 2000):
		last_shadow_ms = now
		_apply_shadow_budget(false, camera, party_origin)
	if now - last_chunk_ms >= 120:
		last_chunk_ms = now
		_update_chunks(false, camera)
	_update_overlay()
	_track_fps()
	_tick_look_pass()

func light_counts() -> Dictionary:
	var visible := 0
	var shadowed := 0
	var total := 0
	if host == null:
		return {"visible": 0, "shadowed": 0, "total": 0}
	var lights: Array = []
	_collect_lights(host, lights)
	for light in lights:
		total += 1
		if light.visible and light.is_visible_in_tree():
			visible += 1
		if light.shadow_enabled:
			shadowed += 1
	return {"visible": visible, "shadowed": shadowed, "total": total}

func _apply_project_defaults() -> void:
	var viewport := host.get_viewport() if host != null else null
	if viewport != null:
		viewport.msaa_3d = Viewport.MSAA_DISABLED
		var aa := str(config.get("screen_aa", "fxaa")).to_lower()
		var method := str(ProjectSettings.get_setting("rendering/renderer/rendering_method", ""))
		var compatibility := method == "gl_compatibility" or RenderingServer.get_current_rendering_driver_name() == "opengl3"
		if compatibility:
			viewport.screen_space_aa = Viewport.SCREEN_SPACE_AA_DISABLED
			viewport.use_taa = false
		elif aa == "taa":
			viewport.screen_space_aa = Viewport.SCREEN_SPACE_AA_DISABLED
			viewport.use_taa = true
		elif aa == "off":
			viewport.screen_space_aa = Viewport.SCREEN_SPACE_AA_DISABLED
			viewport.use_taa = false
		else:
			viewport.use_taa = false
			viewport.screen_space_aa = Viewport.SCREEN_SPACE_AA_FXAA
	if bool(config.get("occlusion_culling", true)):
		RenderingServer.viewport_set_use_occlusion_culling(host.get_viewport().get_viewport_rid(), true)

func look_pass_enabled() -> bool:
	var quality := quality_name()
	return bool(config.get("look_pass", true)) and quality != "low"

func apply_environment(environment: Environment) -> void:
	if environment == null:
		return
	environment.fog_density *= YAML.as_float(config, "fog_density_scale", 0.55, 0.0, 2.0)
	environment.glow_enabled = true
	environment.glow_intensity = YAML.as_float(config, "glow_intensity", 0.18, 0.0, 2.0)
	environment.glow_bloom = 0.04
	environment.glow_hdr_threshold = 1.1
	if not look_pass_enabled():
		return
	environment.tonemap_mode = Environment.TONE_MAPPER_ACES
	environment.tonemap_exposure = YAML.as_float(config, "exposure", 0.92, 0.4, 2.0)
	environment.adjustment_enabled = true
	environment.adjustment_saturation = YAML.as_float(config, "saturation", 0.82, 0.0, 2.0)
	environment.adjustment_contrast = YAML.as_float(config, "contrast", 1.02, 0.5, 2.0)
	environment.fog_enabled = true
	environment.fog_density = maxf(environment.fog_density, YAML.as_float(config, "height_fog", 0.012, 0.0, 0.08))
	environment.fog_height = 0.4
	environment.fog_height_density = 0.18
	var method := str(ProjectSettings.get_setting("rendering/renderer/rendering_method", ""))
	var driver := RenderingServer.get_current_rendering_driver_name()
	if bool(config.get("ssao", true)) and quality_name() != "low" and method == "forward_plus" and driver != "opengl3":
		environment.ssao_enabled = true
		environment.ssao_radius = 1.2
		environment.ssao_intensity = 1.4
	_apply_dof()
	if bool(config.get("flame_bloom", true)):
		environment.glow_enabled = true
		environment.glow_hdr_threshold = 0.85
		environment.glow_bloom = 0.12

func _apply_dof() -> void:
	if host == null:
		return
	var camera := host.get_viewport().get_camera_3d()
	if camera == null:
		return
	if quality_name() == "low" or not look_pass_enabled():
		camera.attributes = null
		return
	var attrs := CameraAttributesPractical.new()
	attrs.dof_blur_far_enabled = true
	attrs.dof_blur_near_enabled = true
	attrs.dof_blur_far_distance = 26.0
	attrs.dof_blur_far_transition = 10.0
	attrs.dof_blur_near_distance = 6.0
	attrs.dof_blur_near_transition = 4.0
	attrs.dof_blur_amount = 0.07
	camera.attributes = attrs

var _cloud: MeshInstance3D
var _cloud_drift := 0.0

func _ensure_cloud_shadow() -> void:
	if host == null or quality_name() == "low" or not look_pass_enabled():
		if _cloud != null:
			_cloud.visible = false
		return
	if _cloud != null and is_instance_valid(_cloud):
		_cloud.visible = true
		return
	_cloud = MeshInstance3D.new()
	_cloud.name = "CloudShadows"
	var plane := PlaneMesh.new()
	plane.size = Vector2(48.0, 40.0)
	_cloud.mesh = plane
	var mat := ShaderMaterial.new()
	mat.shader = load("res://shaders/cloud_shadow.gdshader")
	_cloud.material_override = mat
	_cloud.position = Vector3(16.0, 0.08, 12.0)
	var plane_mesh := _cloud.mesh as PlaneMesh
	if plane_mesh != null:
		plane_mesh.size = Vector2(56.0, 44.0)
	_cloud.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	host.add_child(_cloud)

func _tick_look_pass() -> void:
	_ensure_cloud_shadow()
	if _cloud != null and is_instance_valid(_cloud) and _cloud.visible:
		_cloud_drift += 0.0008
		var mat := _cloud.material_override as ShaderMaterial
		if mat != null:
			mat.set_shader_parameter("drift", _cloud_drift)
	if host == null or not look_pass_enabled() or not bool(config.get("light_flicker", true)):
		return
	var t := Time.get_ticks_msec() * 0.001
	var lights: Array = []
	_collect_lights(host, lights)
	for light in lights:
		if light is OmniLight3D and _is_flame_light(light):
			var base := float(light.get_meta("base_energy", light.light_energy))
			light.set_meta("base_energy", base)
			light.light_energy = base * (0.88 + 0.12 * sin(t * 7.0 + light.global_position.x))

func _is_flame_light(light: Node) -> bool:
	var cursor: Node = light
	while cursor != null:
		var named := str(cursor.name).to_lower()
		if named == "lights" or named.contains("torch") or named.contains("brazier") or named.contains("candle") or named.contains("hearth") or named.contains("lantern") or named.contains("flame") or named.contains("fire"):
			return true
		cursor = cursor.get_parent()
	return false

func _prepare_static_tree(node: Node) -> void:
	_batch_repeated_meshes(node)
	_apply_visibility_range(node, YAML.as_float(config, "visibility_range_props", 0.0, 0.0, 400.0))

func _prepare_lights(lights_root: Node) -> void:
	for child in lights_root.get_children():
		if child is OmniLight3D:
			var light := child as OmniLight3D
			light.shadow_enabled = false
			light.omni_attenuation = 1.4
			var light_range := YAML.as_float(config, "visibility_range_lights", 0.0, 0.0, 400.0)
			light.distance_fade_enabled = light_range > 0.0
			if light.distance_fade_enabled:
				light.distance_fade_begin = light_range
				light.distance_fade_length = YAML.as_float(config, "visibility_fade", 4.0, 0.5, 20.0)
			_add_blob_shadow(light)
		elif child is MeshInstance3D:
			_set_visibility_range(child as GeometryInstance3D, YAML.as_float(config, "visibility_range_flames", 0.0, 0.0, 400.0))

func _apply_visibility_range(node: Node, range_end: float) -> void:
	if node is GeometryInstance3D:
		_set_visibility_range(node as GeometryInstance3D, range_end)
	for child in node.get_children():
		_apply_visibility_range(child, range_end)

func _set_visibility_range(geom: GeometryInstance3D, range_end: float) -> void:
	# Godot measures visibility_range from the camera. A zero end keeps the
	# mesh visible at every zoom; chunk activation uses the look-at instead.
	if range_end <= 0.0:
		geom.visibility_range_end = 0.0
		geom.visibility_range_begin = 0.0
		geom.visibility_range_fade_mode = GeometryInstance3D.VISIBILITY_RANGE_FADE_DISABLED
		return
	geom.visibility_range_end = range_end
	geom.visibility_range_end_margin = YAML.as_float(config, "visibility_fade", 4.0, 0.5, 20.0)
	geom.visibility_range_fade_mode = GeometryInstance3D.VISIBILITY_RANGE_FADE_SELF

func _batch_repeated_meshes(root: Node) -> void:
	var groups := {}
	_collect_batchable(root, groups)
	for key in groups.keys():
		var entries: Array = groups[key]
		if entries.size() < 3:
			continue
		var sample: MeshInstance3D = entries[0]
		var mm := MultiMesh.new()
		mm.transform_format = MultiMesh.TRANSFORM_3D
		mm.mesh = sample.mesh
		mm.instance_count = entries.size()
		var batch := MultiMeshInstance3D.new()
		batch.name = "Batch_%s" % str(key).substr(0, 24)
		root.add_child(batch)
		var to_local := batch.global_transform.affine_inverse()
		for i in entries.size():
			var inst: MeshInstance3D = entries[i]
			mm.set_instance_transform(i, to_local * inst.global_transform)
			inst.visible = false
			inst.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		batch.multimesh = mm
		if sample.material_override != null:
			batch.material_override = sample.material_override
		batch.cast_shadow = sample.cast_shadow
		_set_visibility_range(batch, YAML.as_float(config, "visibility_range_props", 0.0, 0.0, 400.0))

func _collect_batchable(node: Node, groups: Dictionary) -> void:
	if node is MeshInstance3D:
		var mesh_inst := node as MeshInstance3D
		var parent_name := str(mesh_inst.get_parent().name) if mesh_inst.get_parent() != null else ""
		var named := str(mesh_inst.name)
		var ancestor := mesh_inst.get_parent()
		var under_repeat := parent_name.begins_with("Floor") or parent_name == "Floors" or parent_name.begins_with("Wall") or parent_name == "Walls" or named.begins_with("Floor") or named.begins_with("Wall")
		while ancestor != null and not under_repeat:
			var ancestor_name := str(ancestor.name)
			if ancestor_name == "Floors" or ancestor_name == "Walls" or ancestor_name.begins_with("Floor") or ancestor_name.begins_with("Wall"):
				under_repeat = true
				break
			ancestor = ancestor.get_parent()
		if mesh_inst.mesh != null and mesh_inst.is_visible_in_tree() and under_repeat:
			var key := str(mesh_inst.mesh.get_rid().get_id())
			if not groups.has(key):
				groups[key] = []
			groups[key].append(mesh_inst)
	# Instanced scenes keep the mesh on a child.
	if node.get_child_count() == 1 and node.get_child(0) is MeshInstance3D:
		_collect_batchable(node.get_child(0), groups)
		return
	for child in node.get_children():
		if child is MultiMeshInstance3D:
			continue
		_collect_batchable(child, groups)

func _chunk_tree(root: Node) -> void:
	var size := YAML.as_float(config, "chunk_size", 8.0, 2.0, 32.0)
	var buckets := {}
	for child in root.get_children():
		if str(child.name) == "Chunks" or str(child.name) == "Occluders":
			continue
		if child is MultiMeshInstance3D:
			continue
		var origin := Vector3.ZERO
		if child is Node3D:
			origin = (child as Node3D).global_position
		var key := "%d:%d" % [int(floor(origin.x / size)), int(floor(origin.z / size))]
		if not buckets.has(key):
			buckets[key] = []
		buckets[key].append(child)
	if buckets.is_empty():
		return
	var holder := Node3D.new()
	holder.name = "Chunks"
	root.add_child(holder)
	for key in buckets.keys():
		var chunk := Node3D.new()
		chunk.name = "Chunk_%s" % str(key).replace(":", "_")
		holder.add_child(chunk)
		var members: Array = buckets[key]
		var center := Vector3.ZERO
		for member in members:
			if member is Node3D:
				center += (member as Node3D).global_position
			member.reparent(chunk)
		if members.size() > 0:
			center /= float(members.size())
		chunk.set_meta("chunk_center", center)
		chunks.append(chunk)

func _update_chunks(force: bool, camera: Camera3D = null) -> void:
	if camera == null and host != null:
		camera = host.get_viewport().get_camera_3d()
	if camera == null:
		return
	var margin := YAML.as_float(config, "chunk_margin", 10.0, 0.0, 40.0)
	var max_zoom := YAML.as_float(config, "max_zoom_distance", 28.0, 8.0, 80.0)
	var range_end := YAML.as_float(config, "chunk_focus_range", 120.0, 32.0, 400.0)
	range_end = maxf(range_end, max_zoom + margin + 24.0)
	var focus := focus_point
	if focus == Vector3.ZERO:
		focus = camera.global_position
	for chunk in chunks:
		if chunk == null or not is_instance_valid(chunk):
			continue
		var center: Vector3 = chunk.get_meta("chunk_center", chunk.global_position)
		var flat := Vector3(center.x, focus.y, center.z)
		var near := focus.distance_to(flat) <= range_end
		var in_view := _chunk_in_frustum(camera, center, margin)
		var close_zoom := camera.global_position.distance_to(focus) <= 12.0
		var active := near and (in_view or close_zoom or focus.distance_to(flat) <= margin * 3.0)
		if force or chunk.visible != active:
			chunk.visible = active
			chunk.process_mode = Node.PROCESS_MODE_INHERIT if active else Node.PROCESS_MODE_DISABLED

func _chunk_in_frustum(camera: Camera3D, center: Vector3, margin: float) -> bool:
	if camera.is_position_in_frustum(center):
		return true
	var extent := YAML.as_float(config, "chunk_size", 8.0, 2.0, 32.0) * 0.5 + margin
	for offset in [
		Vector3(extent, 0.0, 0.0),
		Vector3(-extent, 0.0, 0.0),
		Vector3(0.0, 0.0, extent),
		Vector3(0.0, 0.0, -extent),
		Vector3(extent, 0.0, extent),
		Vector3(-extent, 0.0, -extent),
		Vector3(extent, 2.0, -extent),
		Vector3(-extent, 2.0, extent),
	]:
		if camera.is_position_in_frustum(center + offset):
			return true
	return false

func _add_wall_occluders(board: Node) -> void:
	if not bool(config.get("occlusion_culling", true)):
		return
	var walls := board.find_child("Walls", true, false)
	if walls == null:
		return
	var occluder := OccluderInstance3D.new()
	occluder.name = "WallOccluders"
	var shape := BoxOccluder3D.new()
	shape.size = Vector3(2.0, 2.6, 0.4)
	# One occluder instance per wall piece keeps the bake cheap and local.
	board.add_child(occluder)
	var baked := ArrayOccluder3D.new()
	var vertices := PackedVector3Array()
	var indices := PackedInt32Array()
	for child in walls.get_children():
		if not (child is Node3D):
			continue
		_append_box_occluder(vertices, indices, (child as Node3D).global_transform, Vector3(1.0, 1.3, 0.22))
	if vertices.is_empty():
		occluder.queue_free()
		return
	baked.vertices = vertices
	baked.indices = indices
	occluder.occluder = baked

func _append_box_occluder(vertices: PackedVector3Array, indices: PackedInt32Array, xf: Transform3D, extents: Vector3) -> void:
	var start := vertices.size()
	for x in [-1.0, 1.0]:
		for y in [-1.0, 1.0]:
			for z in [-1.0, 1.0]:
				vertices.append(xf * Vector3(extents.x * x, extents.y * y + extents.y, extents.z * z))
	var faces := [
		0, 1, 3, 0, 3, 2,
		4, 6, 7, 4, 7, 5,
		0, 4, 5, 0, 5, 1,
		2, 3, 7, 2, 7, 6,
		0, 2, 6, 0, 6, 4,
		1, 5, 7, 1, 7, 3,
	]
	for index in faces:
		indices.append(start + index)

func _apply_shadow_budget(force: bool, camera: Camera3D = null, party_origin: Vector3 = Vector3.ZERO) -> void:
	if host == null:
		return
	if camera == null:
		camera = host.get_viewport().get_camera_3d()
	var origin := party_origin
	if camera != null:
		origin = camera.global_position
	if party_origin != Vector3.ZERO:
		origin = origin.lerp(party_origin, 0.5)
	var lights: Array = []
	_collect_lights(host, lights)
	var scored: Array = []
	for light in lights:
		if light is DirectionalLight3D:
			light.shadow_enabled = true
			continue
		var dist := origin.distance_to(light.global_position)
		scored.append({"light": light, "dist": dist})
	scored.sort_custom(func(a, b): return float(a.dist) < float(b.dist))
	var budget := shadow_budget()
	for i in scored.size():
		var light: Light3D = scored[i].light
		var want := i < budget
		if force or light.shadow_enabled != want:
			light.shadow_enabled = want
			if light is OmniLight3D:
				(light as OmniLight3D).omni_shadow_mode = OmniLight3D.SHADOW_CUBE if want else OmniLight3D.SHADOW_CUBE

func _collect_lights(node: Node, out: Array) -> void:
	if node is Light3D:
		out.append(node)
	for child in node.get_children():
		_collect_lights(child, out)

func _ensure_blob_resources() -> void:
	if blob_mesh != null:
		return
	var mesh := CylinderMesh.new()
	mesh.top_radius = 0.85
	mesh.bottom_radius = 0.85
	mesh.height = 0.03
	mesh.radial_segments = 12
	blob_mesh = mesh
	blob_material = StandardMaterial3D.new()
	blob_material.albedo_color = Color(0.02, 0.015, 0.01, 0.42)
	blob_material.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
	blob_material.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
	blob_material.cull_mode = BaseMaterial3D.CULL_DISABLED

func _add_blob_shadow(light: OmniLight3D) -> void:
	if light.get_node_or_null("BlobShadow") != null:
		return
	var blob := MeshInstance3D.new()
	blob.name = "BlobShadow"
	blob.mesh = blob_mesh
	blob.material_override = blob_material
	blob.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	blob.position = Vector3(0.0, -1.52, 0.0)
	light.add_child(blob)
	_set_visibility_range(blob, YAML.as_float(config, "visibility_range_lights", 0.0, 0.0, 400.0))

func _ensure_overlay() -> void:
	if overlay != null or host == null:
		return
	overlay = CanvasLayer.new()
	overlay.layer = 80
	overlay.name = "DebugOverlay"
	host.add_child(overlay)
	var panel := PanelContainer.new()
	panel.name = "DebugPanel"
	panel.position = Vector2(16, 120)
	panel.visible = false
	overlay.add_child(panel)
	overlay_label = Label.new()
	overlay_label.name = "DebugLabel"
	overlay_label.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	overlay_label.custom_minimum_size = Vector2(420, 0)
	panel.add_child(overlay_label)
	overlay.set_meta("panel", panel)

func toggle_overlay() -> void:
	overlay_visible = not overlay_visible
	if overlay != null:
		var panel: CanvasItem = overlay.get_meta("panel")
		if panel != null:
			panel.visible = overlay_visible

func _update_overlay() -> void:
	if not overlay_visible or overlay_label == null:
		return
	var counts := light_counts()
	var fps := Engine.get_frames_per_second()
	var frame_ms := 1000.0 / maxf(fps, 0.001)
	var draws := int(Performance.get_monitor(Performance.RENDER_TOTAL_DRAW_CALLS_IN_FRAME))
	var prims := int(Performance.get_monitor(Performance.RENDER_TOTAL_PRIMITIVES_IN_FRAME))
	overlay_label.text = "FPS %.1f\nFrame %.2f ms\nDraw calls %d\nPrimitives %d\nLights visible %d / shadowed %d\nRenderer %s\nDriver %s\nGPU %s" % [
		fps,
		frame_ms,
		draws,
		prims,
		int(counts.visible),
		int(counts.shadowed),
		str(ProjectSettings.get_setting("rendering/renderer/rendering_method", "")),
		str(RenderingServer.get_current_rendering_driver_name()),
		str(RenderingServer.get_video_adapter_name()),
	]

func _track_fps() -> void:
	var now := Time.get_ticks_msec()
	if fps_window_started_ms == 0:
		fps_window_started_ms = now
	fps_window.append(Engine.get_frames_per_second())
	if now - fps_window_started_ms >= 10000:
		var total := 0.0
		for value in fps_window:
			total += float(value)
		var avg := total / float(maxi(fps_window.size(), 1))
		_append_log("avg_fps_10s %.2f" % avg)
		fps_window.clear()
		fps_window_started_ms = now

func _log_startup() -> void:
	if logged_adapter:
		return
	logged_adapter = true
	_append_log("startup renderer=%s driver=%s adapter=%s quality=%s budget=%d" % [
		str(ProjectSettings.get_setting("rendering/renderer/rendering_method", "")),
		str(RenderingServer.get_current_rendering_driver_name()),
		str(RenderingServer.get_video_adapter_name()),
		quality_name(),
		shadow_budget(),
	])

func _log_area() -> void:
	var counts := light_counts()
	_append_log("area lights visible=%d shadowed=%d total=%d draws=%d prims=%d" % [
		int(counts.visible),
		int(counts.shadowed),
		int(counts.total),
		int(Performance.get_monitor(Performance.RENDER_TOTAL_DRAW_CALLS_IN_FRAME)),
		int(Performance.get_monitor(Performance.RENDER_TOTAL_PRIMITIVES_IN_FRAME)),
	])

func _dress_look_pass(board: Node, lights_root: Node) -> void:
	if host == null or not look_pass_enabled():
		return
	var existing := host.get_node_or_null("LookPassDressing")
	if existing != null:
		existing.queue_free()
	var dressing := Node3D.new()
	dressing.name = "LookPassDressing"
	host.add_child(dressing)
	if bool(config.get("ground_detail", true)) and board != null and board.find_child("Grass", true, false) != null:
		_scatter_ground(dressing)
	if bool(config.get("dust_motes", true)) and quality_name() != "low":
		_add_dust_motes(dressing, lights_root)

func _scatter_ground(dressing: Node3D) -> void:
	var grass_paths: PackedStringArray = [
		"res://assets/kaykit/forest/grass_1_a_color1.glb",
		"res://assets/kaykit/forest/grass_2_b_color1.glb",
	]
	var rock_paths: PackedStringArray = [
		"res://assets/kaykit/forest/rock_1_a_color1.glb",
		"res://assets/kaykit/forest/rock_2_c_color1.glb",
	]
	var spots: Array[Vector3] = [
		Vector3(3.2, 0.0, 4.4), Vector3(6.8, 0.0, 9.1), Vector3(11.4, 0.0, 5.6),
		Vector3(14.2, 0.0, 12.8), Vector3(18.6, 0.0, 7.2), Vector3(21.0, 0.0, 15.4),
		Vector3(24.5, 0.0, 4.8), Vector3(8.4, 0.0, 18.2), Vector3(16.8, 0.0, 20.1),
		Vector3(27.2, 0.0, 11.6), Vector3(4.6, 0.0, 14.8), Vector3(12.2, 0.0, 22.4),
		Vector3(19.4, 0.0, 2.6), Vector3(25.8, 0.0, 18.8), Vector3(9.6, 0.0, 3.1),
		Vector3(22.8, 0.0, 21.5), Vector3(5.5, 0.0, 21.0), Vector3(29.0, 0.0, 8.4),
	]
	for i in spots.size():
		var paths := grass_paths if i % 3 != 0 else rock_paths
		var path := paths[i % paths.size()]
		if not ResourceLoader.exists(path):
			continue
		var packed: PackedScene = load(path)
		if packed == null:
			continue
		var inst := packed.instantiate()
		if inst is Node3D:
			var node := inst as Node3D
			node.position = spots[i]
			node.rotation_degrees.y = float((i * 37) % 360)
			node.scale = Vector3.ONE * (0.55 if i % 3 != 0 else 0.42)
			dressing.add_child(node)

func _add_dust_motes(dressing: Node3D, lights_root: Node) -> void:
	if lights_root == null:
		return
	var lights: Array = []
	_collect_lights(lights_root, lights)
	var placed := 0
	for light in lights:
		if placed >= 4 or not (light is OmniLight3D):
			continue
		var motes := GPUParticles3D.new()
		motes.amount = 10
		motes.lifetime = 3.2
		motes.visibility_aabb = AABB(Vector3(-1.2, -0.4, -1.2), Vector3(2.4, 2.2, 2.4))
		var mesh := SphereMesh.new()
		mesh.radius = 0.025
		mesh.height = 0.05
		var mat := StandardMaterial3D.new()
		mat.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
		mat.albedo_color = Color(1.0, 0.82, 0.48, 0.55)
		mat.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
		mat.billboard_mode = BaseMaterial3D.BILLBOARD_ENABLED
		mesh.material = mat
		motes.draw_pass_1 = mesh
		var process := ParticleProcessMaterial.new()
		process.emission_shape = ParticleProcessMaterial.EMISSION_SHAPE_SPHERE
		process.emission_sphere_radius = 0.55
		process.direction = Vector3(0.0, 1.0, 0.0)
		process.spread = 40.0
		process.initial_velocity_min = 0.04
		process.initial_velocity_max = 0.12
		process.gravity = Vector3(0.0, 0.02, 0.0)
		process.scale_min = 0.4
		process.scale_max = 1.0
		motes.process_material = process
		motes.position = (light as OmniLight3D).global_position + Vector3(0.0, 0.15, 0.0)
		dressing.add_child(motes)
		placed += 1

func _append_log(line: String) -> void:
	DirAccess.make_dir_recursive_absolute(ProjectSettings.globalize_path("user://logs"))
	var path := "user://logs/graphics.log"
	var existing := ""
	if FileAccess.file_exists(path):
		existing = FileAccess.get_file_as_string(path)
	var file := FileAccess.open(path, FileAccess.WRITE)
	if file == null:
		return
	file.store_string(existing + "%s %s\n" % [Time.get_datetime_string_from_system(), line])
