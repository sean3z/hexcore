extends PanelContainer

@onready var log_box: RichTextLabel = %LogBox
@onready var dice_box: RichTextLabel = %DiceBox
@onready var log_scroll: ScrollContainer = %LogScroll
@onready var dice_scroll: ScrollContainer = %DiceScroll

func set_logs(combat_lines: Array, dice_entries: Array) -> void:
	var text := ""
	for line in combat_lines:
		text += str(line) + "\n"
	log_box.text = text
	log_box.custom_minimum_size.y = log_box.get_content_height()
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

func _scroll_now() -> void:
	if log_scroll:
		log_scroll.scroll_vertical = int(log_scroll.get_v_scroll_bar().max_value)
	if dice_scroll:
		dice_scroll.scroll_vertical = int(dice_scroll.get_v_scroll_bar().max_value)
