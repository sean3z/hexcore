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
var shader: Shader

func setup(pal: Dictionary, color_parser) -> void:
	palette = pal
	yaml_color = color_parser
	shader = load("res://vfx/spell_particle.gdshader")

func set_reduced(value: bool) -> void:
	reduced = value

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
	if not cells.is_empty():
		_highlight_cells(cells, pal("vfx_aoe"), 0.85 if not reduced else 0.45)
	var start := _actor_point(units, caster_id, 1.15)
	var finish := start
	if bool(event.get("has_point", false)):
		finish = cell_world(int(event.get("point_x", 0)), int(event.get("point_y", 0))) + Vector3(0, 0.9, 0)
	var targets: Array = event.get("target_ids", [])
	if not targets.is_empty():
		finish = _actor_point(units, str(targets[0]), 1.0)
	match delivery:
		"projectile":
			var count: int = max(1, targets.size())
			if str(event.get("spell_id", "")).ends_with("magic_missile"):
				count = max(count, 3)
			if str(event.get("spell_id", "")).ends_with("scorching_ray"):
				count = max(count, 3)
			for i in count:
				var dest := finish
				if i < targets.size():
					dest = _actor_point(units, str(targets[i]), 1.0)
				_projectile(start, dest + Vector3(0.08 * i, 0.04 * i, 0.0), _cast_color(event, vfx), 0.26 + 0.03 * i)
		"beam":
			_beam(start, finish, _cast_color(event, vfx))
		"cone":
			_cone(start, finish, _cast_color(event, vfx), cells)
		"line":
			_beam(start, finish if cells.is_empty() else cell_world(int(cells.back().x), int(cells.back().y)) + Vector3(0, 0.8, 0), color_for_impact(str(vfx.get("impact", "lightning"))))
		"sphere", "cube", "cylinder":
			_area_burst(cells, color_for_impact(str(vfx.get("impact", ""))), str(vfx.get("impact", "")))
		"touch":
			_burst(finish, color_for_impact(str(vfx.get("impact", "heal"))), str(vfx.get("impact", "heal")), 18)
		"self":
			_burst(start, _cast_color(event, vfx), "magic", 16)
		_:
			if str(vfx.get("impact", "")) == "radiant":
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
	_burst(at, color_for_impact(impact), impact, 26 if not reduced else 12)

func sync_lingers(zones: Array) -> void:
	var seen: Dictionary = {}
	for zone in zones:
		var id := str(zone.get("id", ""))
		seen[id] = true
		if linger_nodes.has(id):
			_refresh_linger(linger_nodes[id], zone)
			continue
		linger_nodes[id] = _spawn_linger(zone)
	for id in linger_nodes.keys():
		if not seen.has(id):
			var node: Node = linger_nodes[id]
			if is_instance_valid(node):
				node.queue_free()
			linger_nodes.erase(id)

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
	mat.set_shader_parameter("energy", 1.35 if reduced else 1.8)
	return mat

func _rune(at: Vector3, color: Color) -> void:
	var mesh := MeshInstance3D.new()
	var plane := PlaneMesh.new()
	plane.size = Vector2(2.2, 2.2)
	mesh.mesh = plane
	mesh.material_override = _mat(color, load(TEX.rune))
	mesh.position = at + Vector3(0, 0.05, 0)
	add_child(mesh)
	var tween := create_tween()
	tween.tween_property(mesh, "scale", Vector3(1.15, 1.15, 1.15), 0.35)
	tween.tween_interval(0.45)
	tween.tween_callback(mesh.queue_free)

func _highlight_cells(cells: Array, color: Color, life: float) -> void:
	for cell in cells:
		var x := 0
		var y := 0
		if cell is Vector2i:
			x = cell.x
			y = cell.y
		elif cell is Dictionary:
			x = int(cell.get("x", 0))
			y = int(cell.get("y", 0))
		var tile := MeshInstance3D.new()
		var box := BoxMesh.new()
		box.size = Vector3(1.85, 0.06, 1.85)
		tile.mesh = box
		var mat := StandardMaterial3D.new()
		mat.albedo_color = color
		mat.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
		mat.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
		tile.material_override = mat
		tile.position = cell_world(x, y) + Vector3(0, 0.04, 0)
		add_child(tile)
		get_tree().create_timer(life).timeout.connect(tile.queue_free)

func _projectile(start: Vector3, finish: Vector3, color: Color, duration: float) -> void:
	var shot := MeshInstance3D.new()
	var quad := QuadMesh.new()
	quad.size = Vector2(0.45, 0.45)
	shot.mesh = quad
	shot.material_override = _mat(color, load(TEX.magic))
	shot.position = start
	add_child(shot)
	_burst(start, color, "magic", 8)
	var tween := create_tween()
	tween.tween_property(shot, "position", finish, duration)
	tween.tween_callback(func() -> void:
		_burst(finish, color, "magic", 14)
		shot.queue_free()
	)

func _beam(start: Vector3, finish: Vector3, color: Color) -> void:
	var mesh := MeshInstance3D.new()
	var cyl := CylinderMesh.new()
	var length := start.distance_to(finish)
	cyl.top_radius = 0.08
	cyl.bottom_radius = 0.08
	cyl.height = max(length, 0.2)
	mesh.mesh = cyl
	mesh.material_override = _mat(color, load(TEX.trace))
	mesh.position = (start + finish) * 0.5
	add_child(mesh)
	mesh.look_at(finish, Vector3.UP)
	mesh.rotate_object_local(Vector3.RIGHT, PI * 0.5)
	_particles(mesh.position, color, load(TEX.spark), 18, Vector3(0, 1, 0), 0.4)
	get_tree().create_timer(0.4).timeout.connect(mesh.queue_free)

func _cone(start: Vector3, finish: Vector3, color: Color, cells: Array) -> void:
	_highlight_cells(cells, Color(color.r, color.g, color.b, 0.45), 0.7)
	var dir := (finish - start)
	dir.y = 0.15
	if dir.length() < 0.1:
		dir = Vector3(1, 0.15, 0)
	_particles(start, color, load(TEX.flame), 36 if not reduced else 16, dir.normalized(), 0.55)

func _area_burst(cells: Array, color: Color, impact: String) -> void:
	if cells.is_empty():
		return
	var mid := Vector3.ZERO
	for cell in cells:
		var x: int = cell.x if cell is Vector2i else int(cell.get("x", 0))
		var y: int = cell.y if cell is Vector2i else int(cell.get("y", 0))
		mid += cell_world(x, y)
	mid /= float(cells.size())
	mid.y = 0.8
	_burst(mid, color, impact, 40 if not reduced else 16)
	if impact == "fire":
		_particles(mid, color, load(TEX.muzzle), 20, Vector3(0, 1, 0), 0.5)

func _burst(at: Vector3, color: Color, impact: String, amount: int) -> void:
	_particles(at, color, texture_for_impact(impact), amount if not reduced else max(6, amount / 2), Vector3(0, 1, 0), 0.45)
	var light := OmniLight3D.new()
	light.light_color = color
	light.light_energy = 3.2 if not reduced else 1.6
	light.omni_range = 4.0
	light.position = at
	add_child(light)
	var tween := create_tween()
	tween.tween_property(light, "light_energy", 0.0, 0.28)
	tween.tween_callback(light.queue_free)

func _heal(at: Vector3) -> void:
	_particles(at, pal("vfx_heal"), load(TEX.light), 22 if not reduced else 10, Vector3(0, 1, 0), 0.6)
	_burst(at, pal("vfx_heal"), "heal", 10)

func _fizzle(at: Vector3) -> void:
	_particles(at, pal("vfx_miss"), load(TEX.smoke), 10, Vector3(0, 1, 0), 0.35)

func _particles(at: Vector3, color: Color, tex: Texture2D, amount: int, direction: Vector3, life: float) -> void:
	var particles := GPUParticles3D.new()
	particles.amount = max(4, amount)
	particles.lifetime = life
	particles.one_shot = true
	particles.explosiveness = 0.85
	particles.emitting = true
	particles.position = at
	var mat := ParticleProcessMaterial.new()
	mat.direction = direction
	mat.spread = 48.0
	mat.initial_velocity_min = 0.8
	mat.initial_velocity_max = 2.6
	mat.gravity = Vector3(0, -0.4, 0)
	mat.scale_min = 0.12
	mat.scale_max = 0.28
	mat.color = color
	particles.process_material = mat
	var draw := QuadMesh.new()
	draw.size = Vector2(0.35, 0.35)
	draw.material = _mat(color, tex)
	particles.draw_pass_1 = draw
	add_child(particles)
	get_tree().create_timer(life + 0.25).timeout.connect(particles.queue_free)

func _spawn_linger(zone: Dictionary) -> Node3D:
	var root := Node3D.new()
	root.name = str(zone.get("id", "linger"))
	add_child(root)
	_refresh_linger(root, zone)
	return root

func _refresh_linger(root: Node3D, zone: Dictionary) -> void:
	for child in root.get_children():
		child.queue_free()
	var preset := str(zone.get("preset", "zone"))
	var color := pal("vfx_linger_fog")
	var tex: Texture2D = load(TEX.fog)
	match preset:
		"web":
			color = pal("vfx_linger_web")
			tex = load(TEX.web)
		"spirit_guardians":
			color = pal("vfx_linger_spirit")
			tex = load(TEX.symbol)
		"darkness":
			color = Color(0.05, 0.05, 0.08, 0.7)
			tex = load(TEX.smoke)
		"fog":
			color = pal("vfx_linger_fog")
			tex = load(TEX.fog)
		_:
			color = pal("vfx_aoe")
			tex = load(TEX.magic_soft)
	var cells: Array = zone.get("cells", [])
	_highlight_cells_persistent(root, cells, color)
	if reduced:
		return
	var mid := Vector3.ZERO
	if cells.is_empty():
		mid = cell_world(int(zone.get("origin_x", 0)), int(zone.get("origin_y", 0)))
	else:
		for cell in cells:
			var x: int = cell.x if cell is Vector2i else int(cell.get("x", 0))
			var y: int = cell.y if cell is Vector2i else int(cell.get("y", 0))
			mid += cell_world(x, y)
		mid /= float(cells.size())
	var particles := GPUParticles3D.new()
	particles.amount = 28
	particles.lifetime = 1.6
	particles.emitting = true
	particles.position = mid + Vector3(0, 0.7, 0)
	var mat := ParticleProcessMaterial.new()
	mat.direction = Vector3(0, 1, 0)
	mat.spread = 80.0
	mat.initial_velocity_min = 0.15
	mat.initial_velocity_max = 0.55
	mat.gravity = Vector3.ZERO
	mat.scale_min = 0.4
	mat.scale_max = 0.9
	mat.color = color
	particles.process_material = mat
	var draw := QuadMesh.new()
	draw.size = Vector2(0.9, 0.9)
	draw.material = _mat(color, tex)
	particles.draw_pass_1 = draw
	root.add_child(particles)

func _highlight_cells_persistent(root: Node3D, cells: Array, color: Color) -> void:
	for cell in cells:
		var x: int = cell.x if cell is Vector2i else int(cell.get("x", 0))
		var y: int = cell.y if cell is Vector2i else int(cell.get("y", 0))
		var tile := MeshInstance3D.new()
		var box := BoxMesh.new()
		box.size = Vector3(1.85, 0.05, 1.85)
		tile.mesh = box
		var mat := StandardMaterial3D.new()
		mat.albedo_color = color
		mat.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
		mat.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
		tile.material_override = mat
		tile.position = cell_world(x, y) + Vector3(0, 0.035, 0)
		root.add_child(tile)
