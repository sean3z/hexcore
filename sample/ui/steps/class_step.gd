extends "res://ui/steps/step_base.gd"

@onready var option_list: VBoxContainer = %OptionList

func refresh() -> void:
	for child in option_list.get_children():
		child.queue_free()
	var current := str(flow.draft.get("class", ""))
	for item in flow.classes:
		var id := str(item.get("id", ""))
		var button := _option_button(str(item.get("name", id)), id == current)
		button.pressed.connect(func():
			flow.apply_class_defaults(id)
			refresh()
		)
		option_list.add_child(button)
