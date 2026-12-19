extends PanelContainer

signal demo_chosen
signal party_chosen(paths: PackedStringArray)
signal create_pressed

@onready var saved_list: VBoxContainer = %SavedList
@onready var demo_button: Button = %DemoButton
@onready var create_button: Button = %CreateButton
@onready var play_button: Button = %PlayButton
@onready var hint_label: Label = %HintLabel

var selected: PackedStringArray = PackedStringArray()

func _ready() -> void:
	demo_button.pressed.connect(func(): demo_chosen.emit())
	create_button.pressed.connect(func(): create_pressed.emit())
	play_button.pressed.connect(func(): party_chosen.emit(selected))
	visible = false

func show_saves(paths: PackedStringArray) -> void:
	selected = PackedStringArray()
	for child in saved_list.get_children():
		saved_list.remove_child(child)
		child.queue_free()
	if paths.is_empty():
		hint_label.text = "No saved characters yet. Use the demo party or create one."
	else:
		hint_label.text = "Choose saved characters, then play. Empty selection uses the demo party."
	for path in paths:
		var captured := str(path)
		var button := Button.new()
		button.toggle_mode = true
		button.text = captured.get_file()
		button.toggled.connect(func(pressed: bool):
			if pressed and not selected.has(captured):
				selected.append(captured)
			elif not pressed:
				var next := PackedStringArray()
				for item in selected:
					if item != captured:
						next.append(item)
				selected = next
		)
		saved_list.add_child(button)
	visible = true
