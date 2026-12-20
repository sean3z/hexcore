extends "res://ui/steps/step_base.gd"

@onready var option_list: VBoxContainer = %OptionList
@onready var subrace_list: VBoxContainer = %SubraceList

func refresh() -> void:
	for child in option_list.get_children():
		child.queue_free()
	for child in subrace_list.get_children():
		child.queue_free()
	var current := str(flow.draft.get("race", ""))
	for item in flow.races:
		var id := str(item.get("id", ""))
		var button := _option_button(str(item.get("name", id)), id == current)
		button.pressed.connect(func():
			flow.apply_race_defaults(id)
			refresh()
		)
		option_list.add_child(button)
	var race: Dictionary = flow.creator.get_race(current)
	for sub in race.get("subraces", []):
		var sid := str(sub.get("id", ""))
		var button := _option_button("Subrace: %s" % sub.get("name", sid), sid == str(flow.draft.get("subrace", "")))
		button.pressed.connect(func():
			flow.set_choice("subrace", sid)
			flow.set_choice("racial_cantrip", "srd51.light" if sid == "high_elf" else "")
			refresh()
		)
		subrace_list.add_child(button)
