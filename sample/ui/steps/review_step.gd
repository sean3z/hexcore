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
	refresh_summary()

func refresh_summary() -> void:
	var spell_line := ""
	var spell_max := int(flow.prepared_spell_max())
	if spell_max > 0:
		spell_line = "\nSpells: %s / %s" % [flow.draft.get("spells", []).size(), spell_max]
	summary.text = "%s\n%s\nSkills: %s%s" % [
		flow.draft.get("name", ""),
		str(flow.draft.get("class", "")).capitalize(),
		flow.readable_skills(flow.draft.get("skills", [])),
		spell_line,
	]
