extends PanelContainer

signal response_chosen(response_id: String)
signal closed

@onready var speaker_label: Label = %SpeakerLabel
@onready var body_label: Label = %BodyLabel
@onready var check_label: Label = %CheckLabel
@onready var response_list: VBoxContainer = %ResponseList
@onready var hint_label: Label = %HintLabel
@onready var close_button: Button = %CloseButton

var can_choose := true

func _ready() -> void:
	mouse_filter = Control.MOUSE_FILTER_STOP
	close_button.pressed.connect(func(): closed.emit())

func show_dialogue(dialogue: Dictionary, local_player_id: String) -> void:
	visible = bool(dialogue.get("active", false))
	if not visible:
		return
	speaker_label.text = str(dialogue.get("speaker", dialogue.get("npc_name", "NPC")))
	body_label.text = str(dialogue.get("text", ""))
	var last_check := str(dialogue.get("last_check", ""))
	check_label.text = last_check
	check_label.visible = last_check != ""
	var initiator := str(dialogue.get("initiator_player_id", ""))
	can_choose = initiator == "" or initiator == local_player_id or bool(dialogue.get("can_choose", true))
	hint_label.text = "Choose a response." if can_choose else "Watching. Only the initiating player chooses."
	for child in response_list.get_children():
		child.queue_free()
	for response in dialogue.get("responses", []):
		var button := Button.new()
		var label := str(response.get("text", ""))
		if bool(response.get("has_check", false)):
			label = "%s  [%s DC %s]" % [label, str(response.get("skill", "check")).capitalize(), str(response.get("dc", 0))]
		button.text = label
		button.disabled = not can_choose
		var response_id := str(response.get("id", ""))
		button.pressed.connect(func(): response_chosen.emit(response_id))
		response_list.add_child(button)
	close_button.disabled = not can_choose
