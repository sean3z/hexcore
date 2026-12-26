extends "res://ui/steps/step_base.gd"

@onready var option_list: VBoxContainer = %OptionList

func refresh() -> void:
	for child in option_list.get_children():
		child.queue_free()
	var current := str(flow.draft.get("background", ""))
	for item in flow.backgrounds:
		var id := str(item.get("id", ""))
		var button := _option_button(str(item.get("name", id)), id == current)
		button.pressed.connect(func():
			flow.set_choice("background", id)
			flow.refresh_defaults(true)
			refresh()
		)
		option_list.add_child(button)
