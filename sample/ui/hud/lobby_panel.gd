extends PanelContainer

signal claim_pressed(actor_id: String)
signal build_pressed
signal load_pressed
signal saved_chosen(path: String)
signal ready_pressed

@onready var lobby_label: Label = %LobbyLabel
@onready var claim_list: VBoxContainer = %ClaimList
@onready var saved_list: VBoxContainer = %SavedList
@onready var build_button: Button = %BuildButton
@onready var load_button: Button = %LoadButton
@onready var ready_button: Button = %ReadyButton

func _ready() -> void:
	build_button.pressed.connect(func(): build_pressed.emit())
	load_button.pressed.connect(func(): load_pressed.emit())
	ready_button.pressed.connect(func(): ready_pressed.emit())
	visible = false

func set_lobby_text(text: String) -> void:
	lobby_label.text = text

func set_claim_ids(actor_ids: Array) -> void:
	if claim_list.get_child_count() > 0:
		return
	for actor_id in actor_ids:
		var captured := str(actor_id)
		var button := Button.new()
		button.text = "Claim %s" % captured.capitalize()
		button.pressed.connect(func(): claim_pressed.emit(captured))
		claim_list.add_child(button)

func show_saved_characters(paths: PackedStringArray) -> void:
	for child in saved_list.get_children():
		saved_list.remove_child(child)
		child.queue_free()
	for path in paths:
		var captured := str(path)
		var button := Button.new()
		button.text = captured.get_file()
		button.pressed.connect(func(): saved_chosen.emit(captured))
		saved_list.add_child(button)
