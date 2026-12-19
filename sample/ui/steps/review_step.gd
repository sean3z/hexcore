extends "res://ui/steps/step_base.gd"

@onready var name_edit: LineEdit = %NameEdit
@onready var summary: Label = %Summary
@onready var save_button: Button = %SaveButton
@onready var load_button: Button = %LoadButton
@onready var level_button: Button = %LevelButton

func _ready() -> void:
	name_edit.text_changed.connect(func(value):
		if flow != null:
			flow.set_choice("name", value)
	)
	save_button.pressed.connect(func():
		if flow != null:
			flow.save_sheet()
	)
	load_button.pressed.connect(func():
		if flow != null:
			flow.load_sheet()
	)
	level_button.pressed.connect(func():
		if flow != null:
			flow.open_level_up()
	)

func refresh() -> void:
	name_edit.text = str(flow.draft.get("name", ""))
	summary.text = "%s\n%s\nSkills: %s" % [
		flow.draft.get("name", ""),
		str(flow.draft.get("class", "")).capitalize(),
		flow.readable_skills(flow.draft.get("skills", [])),
	]
