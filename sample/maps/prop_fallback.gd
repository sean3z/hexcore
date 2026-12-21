extends Node3D

const EXTRAS := {
	"dungeon_stool": "res://assets/kaykit/extras/dungeon/stool.gltf",
	"dungeon_bar": "res://assets/kaykit/extras/dungeon/bar_straight_A.gltf",
}

func _ready() -> void:
	_apply(self)

func _apply(node: Node) -> void:
	var base := str(node.get_meta("prop_base", ""))
	if base != "" and EXTRAS.has(base) and ResourceLoader.exists(str(EXTRAS[base])):
		var packed: PackedScene = load(str(EXTRAS[base]))
		if packed != null and node.get_parent() != null:
			var replacement := packed.instantiate()
			replacement.name = node.name
			replacement.transform = node.transform
			replacement.set_meta("prop_base", base)
			var parent := node.get_parent()
			var index := node.get_index()
			parent.remove_child(node)
			parent.add_child(replacement)
			parent.move_child(replacement, index)
			node.free()
			node = replacement
	for child in node.get_children():
		_apply(child)
