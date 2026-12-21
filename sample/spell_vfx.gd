extends Node3D

const CELL := 2.0
const TEX := {
	"rune": "res://assets/particles/circle_05.png",
	"magic": "res://assets/particles/magic_01.png",
	"magic_soft": "res://assets/particles/magic_04.png",
	"fire": "res://assets/particles/fire_01.png",
	"flame": "res://assets/particles/flame_01.png",
	"smoke": "res://assets/particles/smoke_04.png",
	"fog": "res://assets/particles/smoke_01.png",
	"spark": "res://assets/particles/spark_04.png",
	"spark_b": "res://assets/particles/spark_05.png",
	"light": "res://assets/particles/light_01.png",
	"flare": "res://assets/particles/flare_01.png",
	"star": "res://assets/particles/star_01.png",
	"dirt": "res://assets/particles/dirt_01.png",
	"slash": "res://assets/particles/slash_01.png",
	"trace": "res://assets/particles/trace_01.png",
	"muzzle": "res://assets/particles/muzzle_02.png",
	"symbol": "res://assets/particles/symbol_01.png",
	"twirl": "res://assets/particles/twirl_01.png",
	"web": "res://assets/particles/scratch_01.png",
}

var palette: Dictionary = {}
var yaml_color
var reduced := false
var linger_nodes: Dictionary = {}
var linger_keys: Dictionary = {}
var shader: Shader
var ground_shader: Shader
var orbit_time := 0.0

func setup(pal: Dictionary, color_parser) -> void:
	palette = pal
	yaml_color = color_parser
	shader = load("res://vfx/spell_particle.gdshader")
	ground_shader = load("res://vfx/spell_ground.gdshader")
	set_process(true)

func set_reduced(value: bool) -> void:
	reduced = value

func _process(delta: float) -> void:
	orbit_time += delta
	for id in linger_nodes.keys():
		var root: Node = linger_nodes[id]
		if not is_instance_valid(root):
			continue
		if str(root.get_meta("preset", "")) != "spirit_guardians":
			continue
		var motes: Array = root.get_meta("motes", [])
		var radius := float(root.get_meta("radius", 5.4))
		for i in motes.size():
			var mote: Node3D = motes[i]
			if not is_instance_valid(mote):
				continue
			var angle := orbit_time * (1.1 + 0.08 * float(i)) + float(i) * TAU / float(maxi(1, motes.size()))
			var bob := 0.55 + 0.35 * sin(orbit_time * 2.2 + float(i))
			mote.position = Vector3(cos(angle) * radius * (0.55 + 0.12 * float(i % 3)), bob, sin(angle) * radius * (0.55 + 0.12 * float(i % 3)))

func cell_world(x: int, y: int) -> Vector3:
	return Vector3((float(x) + 0.5) * CELL, 0.0, (float(y) + 0.5) * CELL)

func pal(key: String, fallback: Color = Color.WHITE) -> Color:
	if yaml_color != null:
		return yaml_color.parse(str(palette.get(key, "")), fallback)
	return fallback

func color_for_impact(impact: String) -> Color:
	match impact:
		"fire":
			return pal("vfx_fire")
		"cold":
			return pal("vfx_cold")
		"lightning":
			return pal("vfx_lightning")
		"thunder":
			return pal("vfx_thunder")
		"acid":
			return pal("vfx_acid")
		"poison":
			return pal("vfx_poison")
		"necrotic":
			return pal("vfx_necrotic")
		"radiant":
			return pal("vfx_radiant")
		"force":
			return pal("vfx_force")
		"psychic":
			return pal("vfx_psychic")
		"heal":
			return pal("vfx_heal")
		_:
			return pal("vfx_hit")

func texture_for_impact(impact: String) -> Texture2D:
	match impact:
		"fire":
			return load(TEX.fire)
		"cold":
			return load(TEX.spark)
		"lightning":
			return load(TEX.spark_b)
		"thunder":
			return load(TEX.slash)
		"acid":
			return load(TEX.dirt)
		"poison":
			return load(TEX.smoke)
		"necrotic":
			return load(TEX.smoke)
		"radiant":
			return load(TEX.star)
		"force":
			return load(TEX.magic)
		"psychic":
			return load(TEX.twirl)
		"heal":
			return load(TEX.light)
		_:
			return load(TEX.flare)

func play_cast(event: Dictionary, vfx: Dictionary, units: Dictionary) -> void:
	var caster_id := str(event.get("caster_id", ""))
	if units.has(caster_id):
		var figure: Node3D = units[caster_id]
		if figure.has_method("play_cast"):
			figure.play_cast()
		_rune(figure.global_position, _cast_color(event, vfx))
	var delivery := str(vfx.get("delivery", "none"))
	var cells: Array = event.get("cells", [])
	var spell_id := str(event.get("spell_id", ""))
	var impact := str(vfx.get("impact", ""))
	if not cells.is_empty() and delivery != "projectile":
		_highlight_cells(cells, 0.9)
	var start := _actor_point(units, caster_id, 1.15)
	var finish := start
	if bool(event.get("has_point", false)):
		finish = cell_world(int(event.get("point_x", 0)), int(event.get("point_y", 0))) + Vector3(0, 0.9, 0)
	var targets: Array = event.get("target_ids", [])
	if not targets.is_empty():
		finish = _actor_point(units, str(targets[0]), 1.0)
	if spell_id.ends_with("fireball"):
		_fireball(start, finish, cells)
		return
	match delivery:
		"projectile":
			var count: int = max(1, targets.size())
			if spell_id.ends_with("magic_missile"):
				count = max(count, 3)
			if spell_id.ends_with("scorching_ray"):
				count = max(count, 3)
			var tint := _cast_color(event, vfx)
			if impact == "fire" or spell_id.ends_with("fire_bolt") or spell_id.ends_with("scorching_ray"):
				tint = color_for_impact("fire")
			for i in count:
				var dest := finish
				if i < targets.size():
					dest = _actor_point(units, str(targets[i]), 1.0)
				_projectile(start, dest + Vector3(0.12 * float(i - 1), 0.06 * float(i), 0.0), tint, 0.7 + 0.05 * float(i), impact if impact != "" else "fire")
		"beam":
			_beam(start, finish, _cast_color(event, vfx))
		"cone":
			_cone(start, finish, color_for_impact(impact if impact != "" else "fire"), cells)
		"line":
			var line_end := finish
			if not targets.is_empty():
				line_end = _actor_point(units, str(targets[0]), 1.0)
				var farthest := line_end
				var best := start.distance_to(line_end)
				for target_id in targets:
					var at := _actor_point(units, str(target_id), 1.0)
					var dist := start.distance_to(at)
					if dist >= best:
						best = dist
						farthest = at
				var overshoot := (farthest - start).normalized() * 0.55
				line_end = farthest + overshoot
			elif bool(event.get("has_point", false)):
				line_end = cell_world(int(event.get("point_x", 0)), int(event.get("point_y", 0))) + Vector3(0, 0.9, 0)
			elif not cells.is_empty():
				var last: Variant = cells.back()
				var lx: int = last.x if last is Vector2i else int(last.get("x", 0))
				var ly: int = last.y if last is Vector2i else int(last.get("y", 0))
				line_end = cell_world(lx, ly) + Vector3(0, 0.9, 0)
			_lightning(start, line_end, cells, units, targets)
		"sphere", "cube", "cylinder":
			if spell_id.ends_with("fog_cloud") or str(vfx.get("linger", "")) == "fog":
				_area_burst(cells, pal("vfx_linger_fog"), "fog")
			elif spell_id.ends_with("web") or str(vfx.get("linger", "")) == "web":
				_area_burst(cells, pal("vfx_linger_web"), "force")
			else:
				_area_burst(cells, color_for_impact(impact), impact)
		"touch":
			_burst(finish, color_for_impact(impact if impact != "" else "heal"), impact if impact != "" else "heal", 18)
		"self":
			_burst(start, _cast_color(event, vfx), "magic", 16)
		_:
			if impact == "radiant":
				_burst(finish, color_for_impact("radiant"), "radiant", 20)

func play_resolve(event: Dictionary, vfx: Dictionary, units: Dictionary) -> void:
	var target_id := str(event.get("target_id", ""))
	var at := _actor_point(units, target_id, 1.05)
	var outcome := str(event.get("outcome", ""))
	if outcome == "miss" or (outcome == "save_success" and int(event.get("amount", 0)) <= 0):
		_fizzle(at)
		return
	var impact := str(vfx.get("impact", event.get("damage_type", "")))
	if outcome == "heal" or impact == "heal":
		_heal(at)
		return
	_burst(at, color_for_impact(impact), impact, 22 if not reduced else 10)
	if impact == "lightning":
		_flash(at, color_for_impact("lightning"), 6.0, 5.5)
		_particles(at, color_for_impact("lightning"), load(TEX.spark_b), 18 if not reduced else 8, Vector3(0, 1, 0), 0.35, 0.22, 0.55)

func sync_lingers(zones: Array, units: Dictionary = {}) -> void:
	var seen: Dictionary = {}
	for zone in zones:
		var id := str(zone.get("id", ""))
		seen[id] = true
		var key := _zone_key(zone)
		if linger_nodes.has(id) and str(linger_keys.get(id, "")) == key:
			_place_linger(linger_nodes[id], zone, units)
			continue
		if linger_nodes.has(id):
			var old: Node = linger_nodes[id]
			if is_instance_valid(old):
				old.queue_free()
		linger_nodes[id] = _spawn_linger(zone, units)
		linger_keys[id] = key
	for id in linger_nodes.keys():
		if not seen.has(id):
			var node: Node = linger_nodes[id]
			if is_instance_valid(node):
				node.queue_free()
			linger_nodes.erase(id)
			linger_keys.erase(id)

func _zone_key(zone: Dictionary) -> String:
	return "%s:%s:%s:%s" % [zone.get("preset", ""), zone.get("origin_x", 0), zone.get("origin_y", 0), zone.get("cells", []).size()]

func _cast_color(event: Dictionary, vfx: Dictionary) -> Color:
	var raw := str(vfx.get("cast_color", ""))
	if raw != "" and yaml_color != null:
		return yaml_color.parse(raw, pal("vfx_rune"))
	var school := str(event.get("school", ""))
	return pal("vfx_school_" + school, pal("vfx_rune"))

func _actor_point(units: Dictionary, actor_id: String, height: float) -> Vector3:
	if units.has(actor_id):
		return (units[actor_id] as Node3D).global_position + Vector3(0, height, 0)
	return Vector3(0, height, 0)

func _mat(color: Color, tex: Texture2D) -> ShaderMaterial:
	var mat := ShaderMaterial.new()
	mat.shader = shader
	mat.set_shader_parameter("tint", color)
	mat.set_shader_parameter("albedo_tex", tex)
	mat.set_shader_parameter("energy", 1.6 if reduced else 2.4)
	return mat

func _ground_mat(color: Color, tex: Texture2D) -> ShaderMaterial:
	var mat := ShaderMaterial.new()
	mat.shader = ground_shader
	mat.set_shader_parameter("tint", color)
	mat.set_shader_parameter("use_texture", 1.0 if tex != null else 0.0)
	if tex != null:
		mat.set_shader_parameter("albedo_tex", tex)
	return mat

func _rune(at: Vector3, color: Color) -> void:
	var root := Node3D.new()
	root.position = at + Vector3(0, 0.04, 0)
	add_child(root)
	var ring := MeshInstance3D.new()
	var torus := TorusMesh.new()
	torus.inner_radius = 1.22
	torus.outer_radius = 1.42
	ring.mesh = torus
	var ring_color := Color(color.r, color.g, color.b, 0.0)
	ring.material_override = _ground_mat(ring_color, null)
	root.add_child(ring)
	var inner := MeshInstance3D.new()
	var inner_torus := TorusMesh.new()
	inner_torus.inner_radius = 0.42
	inner_torus.outer_radius = 0.58
	inner.mesh = inner_torus
	inner.material_override = _ground_mat(Color(color.r, color.g, color.b, 0.0), null)
	root.add_child(inner)
	var glyph := inner
	var tween := create_tween()
	tween.tween_method(func(alpha: float) -> void:
		if is_instance_valid(ring):
			var ring_tint: Color = (ring.material_override as ShaderMaterial).get_shader_parameter("tint")
			ring_tint.a = alpha
			(ring.material_override as ShaderMaterial).set_shader_parameter("tint", ring_tint)
		if is_instance_valid(glyph):
			var glyph_tint: Color = (glyph.material_override as ShaderMaterial).get_shader_parameter("tint")
			glyph_tint.a = alpha * 0.8
			(glyph.material_override as ShaderMaterial).set_shader_parameter("tint", glyph_tint)
	, 0.0, 0.95, 0.18)
	tween.tween_interval(0.85)
	tween.tween_method(func(alpha: float) -> void:
		if is_instance_valid(ring):
			var ring_tint: Color = (ring.material_override as ShaderMaterial).get_shader_parameter("tint")
			ring_tint.a = alpha
			(ring.material_override as ShaderMaterial).set_shader_parameter("tint", ring_tint)
		if is_instance_valid(glyph):
			var glyph_tint: Color = (glyph.material_override as ShaderMaterial).get_shader_parameter("tint")
			glyph_tint.a = alpha * 0.8
			(glyph.material_override as ShaderMaterial).set_shader_parameter("tint", glyph_tint)
	, 0.95, 0.0, 0.35)
	tween.tween_callback(root.queue_free)

func _cell_xy(cell: Variant) -> Vector2i:
	if cell is Vector2i:
		return cell
	if cell is Dictionary:
		return Vector2i(int(cell.get("x", 0)), int(cell.get("y", 0)))
	return Vector2i.ZERO

func _highlight_cells(cells: Array, life: float) -> void:
	var tint := pal("vfx_aoe")
	tint.a = 0.16 if not reduced else 0.10
	for cell in cells:
		var xy := _cell_xy(cell)
		var tile := MeshInstance3D.new()
		var box := BoxMesh.new()
		box.size = Vector3(1.72, 0.025, 1.72)
		tile.mesh = box
		var mat := StandardMaterial3D.new()
		mat.albedo_color = tint
		mat.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
		mat.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
		tile.material_override = mat
		tile.position = cell_world(xy.x, xy.y) + Vector3(0, 0.03, 0)
		add_child(tile)
		get_tree().create_timer(life).timeout.connect(tile.queue_free)

func _projectile(start: Vector3, finish: Vector3, color: Color, duration: float, impact: String) -> void:
	var shot := Node3D.new()
	shot.position = start
	add_child(shot)
	var core := MeshInstance3D.new()
	var sphere := SphereMesh.new()
	sphere.radius = 0.32
	sphere.height = 0.64
	core.mesh = sphere
	var core_mat := StandardMaterial3D.new()
	core_mat.albedo_color = color
	core_mat.emission_enabled = true
	core_mat.emission = color
	core_mat.emission_energy_multiplier = 4.5
	core_mat.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
	core.material_override = core_mat
	shot.add_child(core)
	var glow := MeshInstance3D.new()
	var quad := QuadMesh.new()
	quad.size = Vector2(1.25, 1.25)
	glow.mesh = quad
	glow.material_override = _mat(color, load(TEX.flare if impact == "fire" else TEX.magic))
	shot.add_child(glow)
	var light := OmniLight3D.new()
	light.light_color = color
	light.light_energy = 3.4 if not reduced else 1.8
	light.omni_range = 3.2
	shot.add_child(light)
	if not reduced:
		var trail := GPUParticles3D.new()
		trail.amount = 18
		trail.lifetime = 0.28
		trail.emitting = true
		var mat := ParticleProcessMaterial.new()
		mat.direction = Vector3(0, 0.2, 0)
		mat.spread = 18.0
		mat.initial_velocity_min = 0.1
		mat.initial_velocity_max = 0.4
		mat.gravity = Vector3.ZERO
		mat.scale_min = 0.18
		mat.scale_max = 0.4
		mat.color = color
		trail.process_material = mat
		var draw := QuadMesh.new()
		draw.size = Vector2(0.28, 0.28)
		draw.material = _mat(color, load(TEX.flame if impact == "fire" else TEX.trace))
		trail.draw_pass_1 = draw
		shot.add_child(trail)
	var tween := create_tween()
	tween.tween_property(shot, "position", finish, duration)
	tween.tween_callback(func() -> void:
		_burst(finish, color, impact if impact != "" else "magic", 16)
		shot.queue_free()
	)

func _fireball(start: Vector3, finish: Vector3, cells: Array) -> void:
	var color := color_for_impact("fire")
	var shot := Node3D.new()
	shot.position = start
	add_child(shot)
	var core := MeshInstance3D.new()
	var sphere := SphereMesh.new()
	sphere.radius = 0.28
	sphere.height = 0.56
	core.mesh = sphere
	var core_mat := StandardMaterial3D.new()
	core_mat.albedo_color = color
	core_mat.emission_enabled = true
	core_mat.emission = color
	core_mat.emission_energy_multiplier = 5.0
	core_mat.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
	core.material_override = core_mat
	shot.add_child(core)
	var glow := MeshInstance3D.new()
	var quad := QuadMesh.new()
	quad.size = Vector2(1.1, 1.1)
	glow.mesh = quad
	glow.material_override = _mat(Color(1.0, 0.72, 0.25), load(TEX.flare))
	shot.add_child(glow)
	var light := OmniLight3D.new()
	light.light_color = color
	light.light_energy = 4.0
	light.omni_range = 4.0
	shot.add_child(light)
	var tween := create_tween()
	tween.tween_property(shot, "position", finish, 0.55)
	tween.tween_callback(func() -> void:
		shot.queue_free()
		_explode_fireball(finish, cells)
	)

func _explode_fireball(at: Vector3, cells: Array) -> void:
	var color := color_for_impact("fire")
	_flash(at, Color(1.0, 0.85, 0.45), 8.0, 7.0)
	var ball := MeshInstance3D.new()
	var sphere := SphereMesh.new()
	sphere.radius = 0.4
	sphere.height = 0.8
	ball.mesh = sphere
	var mat := StandardMaterial3D.new()
	mat.albedo_color = Color(1.0, 0.45, 0.12, 0.72)
	mat.emission_enabled = true
	mat.emission = Color(1.0, 0.4, 0.08)
	mat.emission_energy_multiplier = 3.2
	mat.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
	mat.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
	ball.material_override = mat
	ball.position = at
	add_child(ball)
	var grow := create_tween()
	grow.tween_property(ball, "scale", Vector3(7.2, 7.2, 7.2), 0.28)
	grow.parallel().tween_property(mat, "albedo_color:a", 0.0, 0.42)
	grow.tween_callback(ball.queue_free)
	_particles(at, color, load(TEX.fire), 36 if not reduced else 14, Vector3(0, 1, 0), 0.55, 0.35, 0.9)
	_particles(at + Vector3(0, 0.4, 0), Color(1.0, 0.7, 0.25), load(TEX.spark), 22 if not reduced else 8, Vector3(0, 1, 0), 0.7, 0.12, 0.3)
	_particles(at + Vector3(0, 1.1, 0), Color(0.25, 0.22, 0.2, 0.8), load(TEX.smoke), 16 if not reduced else 6, Vector3(0, 1, 0), 0.9, 0.5, 1.1)
	var mid := at
	if not cells.is_empty():
		mid = Vector3.ZERO
		for cell in cells:
			var xy := _cell_xy(cell)
			mid += cell_world(xy.x, xy.y)
		mid /= float(cells.size())
	var scorch := MeshInstance3D.new()
	var plane := PlaneMesh.new()
	plane.size = Vector2(7.4, 7.4)
	scorch.mesh = plane
	var scorch_mat := _ground_mat(Color(0.12, 0.06, 0.03, 0.7), load(TEX.dirt))
	scorch.material_override = scorch_mat
	scorch.position = Vector3(mid.x, 0.045, mid.z)
	add_child(scorch)
	var fade := create_tween()
	fade.tween_interval(0.45)
	fade.tween_method(func(alpha: float) -> void:
		if is_instance_valid(scorch):
			var tint: Color = scorch_mat.get_shader_parameter("tint")
			tint.a = alpha
			scorch_mat.set_shader_parameter("tint", tint)
	, 0.7, 0.0, 1.1)
	fade.tween_callback(scorch.queue_free)

func _beam(start: Vector3, finish: Vector3, color: Color) -> void:
	var mesh := MeshInstance3D.new()
	var cyl := CylinderMesh.new()
	var length := start.distance_to(finish)
	cyl.top_radius = 0.07
	cyl.bottom_radius = 0.07
	cyl.height = max(length, 0.2)
	mesh.mesh = cyl
	var mat := StandardMaterial3D.new()
	mat.albedo_color = color
	mat.emission_enabled = true
	mat.emission = color
	mat.emission_energy_multiplier = 3.5
	mat.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
	mesh.material_override = mat
	mesh.position = (start + finish) * 0.5
	add_child(mesh)
	mesh.look_at(finish, Vector3.UP)
	mesh.rotate_object_local(Vector3.RIGHT, PI * 0.5)
	_particles(finish, color, load(TEX.spark), 14, Vector3(0, 1, 0), 0.35, 0.16, 0.4)
	get_tree().create_timer(0.38).timeout.connect(mesh.queue_free)

func _lightning(start: Vector3, finish: Vector3, cells: Array, units: Dictionary, targets: Array) -> void:
	var color := color_for_impact("lightning")
	_flash(start.lerp(finish, 0.5), color, 7.0, 8.0)
	var glow := MeshInstance3D.new()
	var core := MeshInstance3D.new()
	glow.mesh = _bolt_mesh(start, finish, 0.22)
	core.mesh = _bolt_mesh(start, finish, 0.07)
	var glow_mat := _bolt_mat(Color(0.55, 0.78, 1.0, 0.55), Color(0.45, 0.72, 1.0), 3.2)
	var core_mat := _bolt_mat(Color(0.92, 0.97, 1.0, 0.95), Color(0.85, 0.94, 1.0), 6.5)
	glow.material_override = glow_mat
	core.material_override = core_mat
	add_child(glow)
	add_child(core)
	var frames := 3 if not reduced else 2
	for i in frames:
		get_tree().create_timer(0.06 * float(i + 1)).timeout.connect(func() -> void:
			if is_instance_valid(glow):
				glow.mesh = _bolt_mesh(start, finish, 0.20 + 0.04 * float(i % 2))
			if is_instance_valid(core):
				core.mesh = _bolt_mesh(start, finish, 0.05)
		)
	var fade := create_tween()
	fade.tween_interval(0.85)
	fade.tween_method(func(alpha: float) -> void:
		if is_instance_valid(glow):
			glow_mat.albedo_color.a = alpha * 0.55
		if is_instance_valid(core):
			core_mat.albedo_color.a = alpha
	, 1.0, 0.0, 0.22)
	fade.tween_callback(func() -> void:
		if is_instance_valid(glow):
			glow.queue_free()
		if is_instance_valid(core):
			core.queue_free()
	)
	_particles(finish, color, load(TEX.spark_b), 20 if not reduced else 8, Vector3(0, 1, 0), 0.4, 0.18, 0.45)
	_hit_flash(finish, color)
	for target_id in targets:
		var at := _actor_point(units, str(target_id), 1.0)
		_flash(at, color, 6.5, 5.0)
		_hit_flash(at, color)
		_particles(at, color, load(TEX.spark), 16 if not reduced else 6, Vector3(0, 1, 0), 0.35, 0.16, 0.4)
	if targets.is_empty():
		for cell in cells:
			var xy := _cell_xy(cell)
			if (xy.x + xy.y) % 3 == 0:
				_particles(cell_world(xy.x, xy.y) + Vector3(0, 0.6, 0), color, load(TEX.spark_b), 4, Vector3(0, 1, 0), 0.25, 0.1, 0.22)

func _bolt_mat(albedo: Color, emission: Color, energy: float) -> StandardMaterial3D:
	var mat := StandardMaterial3D.new()
	mat.albedo_color = albedo
	mat.emission_enabled = true
	mat.emission = emission
	mat.emission_energy_multiplier = energy
	mat.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
	mat.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
	mat.cull_mode = BaseMaterial3D.CULL_DISABLED
	return mat

func _bolt_mesh(start: Vector3, finish: Vector3, width: float) -> ArrayMesh:
	var points: PackedVector3Array = PackedVector3Array()
	var delta := finish - start
	var length := delta.length()
	var dir := delta.normalized() if length > 0.01 else Vector3.RIGHT
	var side := dir.cross(Vector3.UP)
	if side.length() < 0.01:
		side = Vector3.RIGHT
	side = side.normalized()
	var steps := 10 if not reduced else 6
	points.append(start)
	for i in range(1, steps):
		var t := float(i) / float(steps)
		var jitter := side * randf_range(-0.45, 0.45) + Vector3.UP * randf_range(-0.25, 0.35)
		points.append(start.lerp(finish, t) + jitter + Vector3(0, 0.35, 0))
	points.append(finish)
	var st := SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLE_STRIP)
	for i in points.size():
		var prev := points[maxi(i - 1, 0)]
		var next := points[mini(i + 1, points.size() - 1)]
		var tangent := (next - prev).normalized()
		var n := tangent.cross(Vector3.UP)
		if n.length() < 0.01:
			n = Vector3.RIGHT
		n = n.normalized() * width
		st.add_vertex(points[i] - n)
		st.add_vertex(points[i] + n)
	return st.commit()

func _cone(start: Vector3, finish: Vector3, color: Color, cells: Array) -> void:
	var dir := finish - start
	dir.y = 0.05
	if dir.length() < 0.1:
		dir = Vector3(1, 0.05, 0)
	dir = dir.normalized()
	_particles(start + dir * 0.6, color, load(TEX.flame), 48 if not reduced else 18, dir, 0.55, 0.28, 0.7, 32.0, 3.2, 6.5)
	_particles(start + dir * 1.4, Color(1.0, 0.55, 0.15), load(TEX.fire), 28 if not reduced else 10, dir, 0.5, 0.35, 0.85, 28.0, 2.4, 5.2)
	if not reduced:
		_particles(start + dir * 2.2, Color(0.3, 0.24, 0.2, 0.7), load(TEX.smoke), 12, dir, 0.7, 0.4, 0.9, 24.0, 1.2, 2.6)
	for cell in cells:
		var xy := _cell_xy(cell)
		var at := cell_world(xy.x, xy.y) + Vector3(0, 0.45, 0)
		_particles(at, color, load(TEX.flame), 6 if not reduced else 3, Vector3(0, 1, 0), 0.4, 0.22, 0.5)

func _area_burst(cells: Array, color: Color, impact: String) -> void:
	if cells.is_empty():
		return
	var mid := Vector3.ZERO
	for cell in cells:
		var xy := _cell_xy(cell)
		mid += cell_world(xy.x, xy.y)
	mid /= float(cells.size())
	mid.y = 0.8
	_burst(mid, color, impact, 28 if not reduced else 12)

func _burst(at: Vector3, color: Color, impact: String, amount: int) -> void:
	_particles(at, color, texture_for_impact(impact), amount if not reduced else max(6, amount / 2), Vector3(0, 1, 0), 0.45, 0.18, 0.42)
	_flash(at, color, 3.4 if not reduced else 1.6, 4.0)

func _hit_flash(at: Vector3, color: Color) -> void:
	var flash := MeshInstance3D.new()
	var sphere := SphereMesh.new()
	sphere.radius = 0.42
	sphere.height = 0.84
	flash.mesh = sphere
	var mat := _bolt_mat(Color(color.r, color.g, color.b, 0.9), color.lightened(0.35), 7.5)
	flash.material_override = mat
	flash.position = at
	add_child(flash)
	var tween := create_tween()
	tween.tween_property(flash, "scale", Vector3(1.55, 1.55, 1.55), 0.1)
	tween.tween_method(func(alpha: float) -> void:
		if is_instance_valid(flash):
			mat.albedo_color.a = alpha
	, 0.9, 0.0, 0.38)
	tween.tween_callback(flash.queue_free)

func _flash(at: Vector3, color: Color, energy: float, radius: float) -> void:
	var light := OmniLight3D.new()
	light.light_color = color
	light.light_energy = energy
	light.omni_range = radius
	light.position = at
	add_child(light)
	var tween := create_tween()
	tween.tween_property(light, "light_energy", 0.0, 0.28)
	tween.tween_callback(light.queue_free)

func _heal(at: Vector3) -> void:
	_particles(at, pal("vfx_heal"), load(TEX.light), 22 if not reduced else 10, Vector3(0, 1, 0), 0.6, 0.2, 0.45)
	_flash(at, pal("vfx_heal"), 3.0, 3.5)

func _fizzle(at: Vector3) -> void:
	_particles(at, pal("vfx_miss"), load(TEX.smoke), 10, Vector3(0, 1, 0), 0.35, 0.16, 0.32)

func _particles(at: Vector3, color: Color, tex: Texture2D, amount: int, direction: Vector3, life: float, scale_min: float = 0.16, scale_max: float = 0.38, spread: float = 48.0, vel_min: float = 0.8, vel_max: float = 2.6) -> void:
	var particles := GPUParticles3D.new()
	particles.amount = max(4, amount)
	particles.lifetime = life
	particles.one_shot = true
	particles.explosiveness = 0.8
	particles.emitting = true
	particles.position = at
	var mat := ParticleProcessMaterial.new()
	mat.direction = direction
	mat.spread = spread
	mat.initial_velocity_min = vel_min
	mat.initial_velocity_max = vel_max
	mat.gravity = Vector3(0, -0.2, 0)
	mat.scale_min = scale_min
	mat.scale_max = scale_max
	mat.color = color
	particles.process_material = mat
	var draw := QuadMesh.new()
	draw.size = Vector2(0.55, 0.55)
	draw.material = _mat(color, tex)
	particles.draw_pass_1 = draw
	add_child(particles)
	get_tree().create_timer(life + 0.3).timeout.connect(particles.queue_free)

func _spawn_linger(zone: Dictionary, units: Dictionary) -> Node3D:
	var root := Node3D.new()
	root.name = str(zone.get("id", "linger"))
	add_child(root)
	_build_linger(root, zone)
	_place_linger(root, zone, units)
	return root

func _place_linger(root: Node3D, zone: Dictionary, units: Dictionary) -> void:
	if bool(zone.get("follow_caster", false)):
		var caster_id := str(zone.get("caster_id", ""))
		if units.has(caster_id):
			root.global_position = (units[caster_id] as Node3D).global_position
			return
	root.position = Vector3.ZERO

func _build_linger(root: Node3D, zone: Dictionary) -> void:
	var preset := str(zone.get("preset", "zone"))
	root.set_meta("preset", preset)
	var cells: Array = zone.get("cells", [])
	match preset:
		"spirit_guardians":
			_build_spirit(root, zone)
		"web":
			_build_web(root, cells)
		"fog":
			_build_fog(root, cells)
		_:
			_highlight_cells_persistent(root, cells, pal("vfx_aoe"))

func _build_spirit(root: Node3D, zone: Dictionary) -> void:
	var color := pal("vfx_linger_spirit")
	var radius_feet := float(zone.get("area_size_feet", 15))
	var radius := radius_feet / 5.0 * CELL
	root.set_meta("radius", radius * 0.72)
	var ring := MeshInstance3D.new()
	var torus := TorusMesh.new()
	torus.inner_radius = radius - 0.12
	torus.outer_radius = radius
	ring.mesh = torus
	ring.material_override = _ground_mat(Color(color.r, color.g, color.b, 0.55), null)
	ring.position = Vector3(0, 0.05, 0)
	root.add_child(ring)
	var fill := MeshInstance3D.new()
	var plane := PlaneMesh.new()
	plane.size = Vector2(radius * 2.0, radius * 2.0)
	fill.mesh = plane
	fill.material_override = _ground_mat(Color(color.r, color.g, color.b, 0.12), load(TEX.rune))
	fill.position = Vector3(0, 0.03, 0)
	root.add_child(fill)
	var motes: Array = []
	var count := 4 if reduced else 10
	for i in count:
		var mote := MeshInstance3D.new()
		var quad := QuadMesh.new()
		quad.size = Vector2(0.7, 0.7)
		mote.mesh = quad
		mote.material_override = _mat(Color(1.0, 0.92, 0.55), load(TEX.symbol if i % 2 == 0 else TEX.star))
		root.add_child(mote)
		motes.append(mote)
	root.set_meta("motes", motes)
	if not reduced:
		var light := OmniLight3D.new()
		light.light_color = color
		light.light_energy = 1.6
		light.omni_range = radius
		light.position = Vector3(0, 1.0, 0)
		root.add_child(light)

func _build_web(root: Node3D, cells: Array) -> void:
	var mat := StandardMaterial3D.new()
	mat.albedo_color = Color(0.78, 0.78, 0.76, 0.38)
	mat.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
	mat.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
	mat.cull_mode = BaseMaterial3D.CULL_DISABLED
	var centers: Array[Vector3] = []
	var rng := RandomNumberGenerator.new()
	rng.seed = 17
	for cell in cells:
		var xy := _cell_xy(cell)
		var at := cell_world(xy.x, xy.y) + Vector3(0, 0.18, 0)
		centers.append(at)
		var strands := 2 if reduced else 4
		for i in strands:
			var yaw := rng.randf_range(0.0, TAU)
			var length := rng.randf_range(0.55, 1.05)
			var ox := rng.randf_range(-0.28, 0.28)
			var oz := rng.randf_range(-0.28, 0.28)
			var dir := Vector3(cos(yaw), 0.0, sin(yaw)) * length
			var start := at + Vector3(ox, rng.randf_range(-0.04, 0.08), oz) - dir * 0.5
			var finish := start + dir
			_web_strand(root, start, finish, mat)
	if reduced:
		return
	for i in centers.size():
		var a: Vector3 = centers[i]
		for j in range(i + 1, centers.size()):
			var b: Vector3 = centers[j]
			if a.distance_to(b) < 2.3 and rng.randf() > 0.35:
				var mid_jitter := Vector3(rng.randf_range(-0.12, 0.12), 0.0, rng.randf_range(-0.12, 0.12))
				_web_strand(root, a + mid_jitter, b - mid_jitter, mat)

func _web_strand(root: Node3D, start: Vector3, finish: Vector3, mat: Material) -> void:
	var strand := MeshInstance3D.new()
	var box := BoxMesh.new()
	var delta := finish - start
	box.size = Vector3(0.018, 0.012, max(delta.length(), 0.05))
	strand.mesh = box
	strand.material_override = mat
	var mid := (start + finish) * 0.5
	mid.y = 0.28 + (start.y + finish.y) * 0.15
	strand.position = mid
	root.add_child(strand)
	if delta.length() > 0.01:
		var flat := Vector3(delta.x, 0.0, delta.z)
		strand.rotation.y = atan2(flat.x, flat.z)

func _build_fog(root: Node3D, cells: Array) -> void:
	var color := pal("vfx_linger_fog")
	var step := 2 if reduced else 1
	var index := 0
	for cell in cells:
		if index % step != 0:
			index += 1
			continue
		index += 1
		var xy := _cell_xy(cell)
		var puff := MeshInstance3D.new()
		var quad := QuadMesh.new()
		quad.size = Vector2(4.2, 3.2)
		puff.mesh = quad
		puff.material_override = _mat(Color(0.82, 0.86, 0.9, 0.85), load(TEX.fog))
		puff.position = cell_world(xy.x, xy.y) + Vector3(0, 1.05, 0)
		root.add_child(puff)
		if not reduced:
			var low := MeshInstance3D.new()
			var low_quad := QuadMesh.new()
			low_quad.size = Vector2(2.6, 1.6)
			low.mesh = low_quad
			low.material_override = _mat(Color(0.75, 0.78, 0.82, 0.7), load(TEX.smoke))
			low.position = cell_world(xy.x, xy.y) + Vector3(0.3, 0.55, -0.2)
			root.add_child(low)

func _highlight_cells_persistent(root: Node3D, cells: Array, color: Color) -> void:
	var tint := color
	tint.a = min(tint.a, 0.18)
	for cell in cells:
		var xy := _cell_xy(cell)
		var tile := MeshInstance3D.new()
		var box := BoxMesh.new()
		box.size = Vector3(1.72, 0.025, 1.72)
		tile.mesh = box
		var mat := StandardMaterial3D.new()
		mat.albedo_color = tint
		mat.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
		mat.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
		tile.material_override = mat
		tile.position = cell_world(xy.x, xy.y) + Vector3(0, 0.03, 0)
		root.add_child(tile)
