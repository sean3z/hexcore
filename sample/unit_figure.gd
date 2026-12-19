extends Node3D

var actor_id := ""
var side := "party"
var body: MeshInstance3D
var head: MeshInstance3D
var ring: MeshInstance3D
var label: Label3D
var hp_bar: MeshInstance3D
var hp_fill: MeshInstance3D
var dying := false

func setup(id: String, unit_side: String) -> void:
	actor_id = id
	side = unit_side
	var color := Color(0.28, 0.52, 0.92) if side == "party" else Color(0.82, 0.28, 0.24)
	body = _mesh_instance(_capsule(0.32, 1.15), color)
	body.position = Vector3(0.0, 0.7, 0.0)
	add_child(body)
	head = _mesh_instance(_sphere(0.24), color.lightened(0.15))
	head.position = Vector3(0.0, 1.42, 0.0)
	add_child(head)
	ring = _mesh_instance(_torus(0.42, 0.52), Color(1.0, 0.84, 0.28))
	ring.position = Vector3(0.0, 0.04, 0.0)
	ring.visible = false
	add_child(ring)
	label = Label3D.new()
	label.position = Vector3(0.0, 1.95, 0.0)
	label.font_size = 42
	label.billboard = BaseMaterial3D.BILLBOARD_ENABLED
	label.outline_size = 8
	label.modulate = Color(0.95, 0.95, 0.92)
	add_child(label)
	hp_bar = _mesh_instance(_box(Vector3(0.9, 0.08, 0.08)), Color(0.12, 0.12, 0.14))
	hp_bar.position = Vector3(0.0, 1.72, 0.0)
	add_child(hp_bar)
	hp_fill = _mesh_instance(_box(Vector3(0.86, 0.06, 0.09)), Color(0.3, 0.82, 0.38))
	hp_fill.position = Vector3(0.0, 1.72, 0.0)
	add_child(hp_fill)
	var picker := StaticBody3D.new()
	picker.collision_layer = 2
	picker.collision_mask = 0
	var shape := CollisionShape3D.new()
	var capsule := CapsuleShape3D.new()
	capsule.radius = 0.38
	capsule.height = 1.5
	shape.shape = capsule
	shape.position = Vector3(0.0, 0.8, 0.0)
	picker.add_child(shape)
	picker.set_meta("actor_id", id)
	add_child(picker)

func apply_state(actor: Dictionary, active: bool) -> void:
	var hp := int(actor.get("hp", 0))
	var max_hp: int = max(1, int(actor.get("max_hp", 1)))
	var caption := "%s\n%d/%d" % [str(actor.get("name", actor_id)), hp, max_hp]
	if str(actor.get("concentrating", "")) != "":
		caption += "\nConcentrating"
	if bool(actor.get("surprised", false)):
		caption += "\nSurprised"
	label.text = caption
	ring.visible = active and hp > 0
	var ratio: float = clamp(float(hp) / float(max_hp), 0.0, 1.0)
	hp_fill.scale = Vector3(ratio, 1.0, 1.0)
	hp_fill.position.x = -0.43 * (1.0 - ratio)
	if hp <= 0 and not dying:
		play_death()
	elif hp > 0:
		dying = false
		rotation_degrees = Vector3.ZERO
		visible = true
		_set_alpha(1.0)

func play_death() -> void:
	dying = true
	ring.visible = false
	var tween := create_tween()
	tween.tween_property(self, "rotation_degrees:z", 82.0, 0.45)
	tween.parallel().tween_method(_set_alpha, 1.0, 0.25, 0.55)

func _set_alpha(alpha: float) -> void:
	for mesh in [body, head]:
		var mat := mesh.material_override as StandardMaterial3D
		if mat:
			mat.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
			mat.albedo_color.a = alpha

func _mesh_instance(mesh: Mesh, color: Color) -> MeshInstance3D:
	var node := MeshInstance3D.new()
	node.mesh = mesh
	var mat := StandardMaterial3D.new()
	mat.albedo_color = color
	mat.roughness = 0.72
	node.material_override = mat
	node.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_ON
	return node

func _capsule(radius: float, height: float) -> CapsuleMesh:
	var mesh := CapsuleMesh.new()
	mesh.radius = radius
	mesh.height = height
	return mesh

func _sphere(radius: float) -> SphereMesh:
	var mesh := SphereMesh.new()
	mesh.radius = radius
	mesh.height = radius * 2.0
	return mesh

func _torus(inner: float, outer: float) -> TorusMesh:
	var mesh := TorusMesh.new()
	mesh.inner_radius = inner
	mesh.outer_radius = outer
	return mesh

func _box(size: Vector3) -> BoxMesh:
	var mesh := BoxMesh.new()
	mesh.size = size
	return mesh
