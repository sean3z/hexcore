extends PanelContainer

@onready var log_box: RichTextLabel = %LogBox
@onready var dice_box: RichTextLabel = %DiceBox
@onready var log_scroll: ScrollContainer = %LogScroll
@onready var dice_scroll: ScrollContainer = %DiceScroll

var spell_names: Dictionary = {}

func set_spell_names(names: Dictionary) -> void:
	spell_names = names

func set_logs(combat_lines: Array, dice_entries: Array) -> void:
	var text := "\n\n"
	for line in combat_lines:
		text += _display_log_line(str(line)) + "\n"
	log_box.text = text
	log_box.custom_minimum_size.y = log_box.get_content_height() + 16.0
	var dice_text := ""
	for entry in dice_entries:
		dice_text += "#%s  %s  %s = %s\n" % [
			entry.get("sequence", 0),
			entry.get("notation", ""),
			str(entry.get("dice", [])),
			entry.get("total", 0)
		]
	dice_box.text = dice_text
	dice_box.custom_minimum_size.y = dice_box.get_content_height()
	scroll_to_end()

func scroll_to_end() -> void:
	_scroll_now()
	await get_tree().process_frame
	if log_box:
		log_box.custom_minimum_size.y = log_box.get_content_height()
	if dice_box:
		dice_box.custom_minimum_size.y = dice_box.get_content_height()
	_scroll_now()
	await get_tree().process_frame
	_scroll_now()

func _display_log_line(line: String) -> String:
	var shown := line
	for spell_id in spell_names.keys():
		shown = shown.replace(str(spell_id), str(spell_names[spell_id]))
	return shown

func _gui_input(event: InputEvent) -> void:
	if event is InputEventMouseButton:
		accept_event()

func _scroll_now() -> void:
	if log_scroll:
		var bar := log_scroll.get_v_scroll_bar()
		var max_scroll := maxi(0, int(bar.max_value - bar.page))
		log_scroll.scroll_vertical = maxi(0, max_scroll - 24)
	if dice_scroll:
		dice_scroll.scroll_vertical = int(dice_scroll.get_v_scroll_bar().max_value)
