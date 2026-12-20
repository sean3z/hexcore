extends "res://ui/steps/step_base.gd"

@onready var option_list: VBoxContainer = %OptionList
@onready var hint: Label = %Hint

func refresh() -> void:
	for child in option_list.get_children():
		child.queue_free()
	var info: Dictionary = flow.creator.get_class(str(flow.draft.get("class", "fighter")))
	var need := int(info.get("skill_choice_count", 0))
	var granted: Array = flow.granted_skills()
	var selected: Array = flow.draft.get("skills", []).duplicate()
	hint.text = "Choose %d skills. Selected: %s / %s" % [need, selected.size(), need]
	for skill in info.get("skill_choices", []):
		var already := granted.has(skill)
		var button := _option_button(flow.readable_skill(str(skill)), selected.has(skill) or already)
		button.disabled = already
		if already:
			button.text = "%s (already granted)" % flow.readable_skill(str(skill))
		button.pressed.connect(func():
			if already:
				return
			if selected.has(skill):
				selected.erase(skill)
			elif selected.size() < need:
				selected.append(skill)
			flow.set_choice("skills", selected)
			refresh()
		)
		option_list.add_child(button)
