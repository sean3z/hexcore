extends PanelContainer

@onready var log_box: RichTextLabel = %LogBox
@onready var dice_box: RichTextLabel = %DiceBox
@onready var log_scroll: ScrollContainer = %LogScroll
@onready var dice_scroll: ScrollContainer = %DiceScroll

var spell_names: Dictionary = {}

func set_spell_names(names: Dictionary) -> void:
	spell_names = names

func _ready() -> void:
	var title := get_node_or_null("Box/LogTitle")
	if title is Label:
		(title as Label).mouse_filter = Control.MOUSE_FILTER_STOP
		(title as Label).clip_text = false
		(title as Label).gui_input.connect(func(event: InputEvent):
			if event is InputEventMouseButton and event.pressed:
				_toggle_collapsed()
		)
	if log_box != null:
		log_box.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
		log_box.scroll_active = false
	if dice_box != null:
		dice_box.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART

func fit_available(_width: float, short: bool, narrow: bool) -> void:
	var dice_title := get_node_or_null("Box/DiceTitle")
	if dice_scroll != null:
		dice_scroll.visible = not short
	if dice_title != null:
		dice_title.visible = not short
	custom_minimum_size = Vector2(220.0 if narrow else 260.0, 140.0 if short else 180.0)
	_fit_log_width()
	_scroll_now()

func _toggle_collapsed() -> void:
	var collapsed := log_scroll.visible
	log_scroll.visible = not collapsed
	dice_scroll.visible = not collapsed
	var dice_title := get_node_or_null("Box/DiceTitle")
	if dice_title:
		dice_title.visible = not collapsed
	var tween := create_tween()
	tween.tween_property(self, "modulate:a", 0.92 if collapsed else 1.0, 0.14)

func set_logs(combat_lines: Array, dice_entries: Array) -> void:
	var text := ""
	for line in combat_lines:
		text += _display_log_line(str(line)) + "\n"
	log_box.text = text
	_fit_log_width()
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
	_fit_log_width()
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

func _fit_log_width() -> void:
	if log_scroll != null and log_box != null:
		var width := maxf(log_scroll.size.x - 28.0, 180.0)
		log_box.custom_minimum_size.x = width
		log_box.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	if dice_scroll != null and dice_box != null:
		var dice_width := maxf(dice_scroll.size.x - 16.0, 160.0)
		dice_box.custom_minimum_size.x = dice_width
		dice_box.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART

func _display_log_line(line: String) -> String:
	var shown := line
	for spell_id in spell_names.keys():
		shown = shown.replace(str(spell_id), str(spell_names[spell_id]))
	shown = shown.replace("join radius", "join radius".replace(" ", "\u00a0"))
	shown = shown.replace("combat zone", "combat zone".replace(" ", "\u00a0"))
	return shown

func _gui_input(event: InputEvent) -> void:
	if event is InputEventMouseButton:
		accept_event()

func _scroll_now() -> void:
	if log_scroll:
		var bar := log_scroll.get_v_scroll_bar()
		var max_scroll := maxi(0, int(bar.max_value - bar.page))
		log_scroll.scroll_vertical = max_scroll
	if dice_scroll:
		dice_scroll.scroll_vertical = int(dice_scroll.get_v_scroll_bar().max_value)
