extends Control

signal demo_chosen
signal party_chosen(paths: PackedStringArray)
signal create_pressed

@onready var saved_list: VBoxContainer = %SavedList
@onready var slot_list: VBoxContainer = %SlotList
@onready var picker: VBoxContainer = %Picker
@onready var picker_hint: Label = %PickerHint
@onready var picker_back: Button = %PickerBack
@onready var demo_button: Button = %DemoButton
@onready var create_button: Button = %CreateButton
@onready var play_button: Button = %PlayButton
@onready var hint_label: Label = %HintLabel

var saved_paths: PackedStringArray = PackedStringArray()
var slot_paths: PackedStringArray = PackedStringArray()
var picking_slot := -1
const SLOT_COUNT := 4

func _ready() -> void:
	demo_button.pressed.connect(func(): demo_chosen.emit())
	create_button.pressed.connect(func(): create_pressed.emit())
	play_button.pressed.connect(_emit_party)
	picker_back.pressed.connect(_close_picker)
	visible = false
	set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)

func show_saves(paths: PackedStringArray) -> void:
	saved_paths = paths
	slot_paths = PackedStringArray()
	slot_paths.resize(SLOT_COUNT)
	for i in SLOT_COUNT:
		slot_paths[i] = ""
	picking_slot = -1
	_rebuild_slots()
	_close_picker()
	if paths.is_empty():
		hint_label.text = tr("No saved characters yet. Use the demo party or create one. Click an Unassigned slot after you have a save.")
	else:
		hint_label.text = tr("Click an Unassigned slot to choose a saved character, then play. Empty selection uses the demo party.")
	visible = true

func selected_paths() -> PackedStringArray:
	var selected := PackedStringArray()
	for path in slot_paths:
		if str(path) != "":
			selected.append(str(path))
	return selected

func _emit_party() -> void:
	party_chosen.emit(selected_paths())

func _rebuild_slots() -> void:
	for child in slot_list.get_children():
		slot_list.remove_child(child)
		child.queue_free()
	for i in SLOT_COUNT:
		var button := Button.new()
		button.custom_minimum_size = Vector2(0, 40)
		button.size_flags_horizontal = Control.SIZE_EXPAND_FILL
		var path := str(slot_paths[i])
		if path == "":
			button.text = tr("Unassigned")
		else:
			button.text = path.get_file()
		var captured := i
		button.pressed.connect(func(): _open_picker(captured))
		slot_list.add_child(button)

func _open_picker(slot_index: int) -> void:
	picking_slot = slot_index
	picker.visible = true
	slot_list.visible = false
	picker_hint.text = "Choose a character for slot %d, or clear it." % (slot_index + 1)
	for child in saved_list.get_children():
		saved_list.remove_child(child)
		child.queue_free()
	var clear_button := Button.new()
	clear_button.text = tr("Leave Unassigned")
	clear_button.pressed.connect(func(): _assign_slot(""))
	saved_list.add_child(clear_button)
	if saved_paths.is_empty():
		var empty := Label.new()
		empty.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
		empty.text = tr("No saved characters yet. Create one, then return to this slot.")
		saved_list.add_child(empty)
	for path in saved_paths:
		var captured := str(path)
		var button := Button.new()
		button.text = captured.get_file()
		button.pressed.connect(func(): _assign_slot(captured))
		saved_list.add_child(button)

func _assign_slot(path: String) -> void:
	if picking_slot < 0 or picking_slot >= slot_paths.size():
		return
	if path != "":
		for i in slot_paths.size():
			if i != picking_slot and str(slot_paths[i]) == path:
				slot_paths[i] = ""
	slot_paths[picking_slot] = path
	_rebuild_slots()
	_close_picker()

func _close_picker() -> void:
	picking_slot = -1
	picker.visible = false
	slot_list.visible = true
