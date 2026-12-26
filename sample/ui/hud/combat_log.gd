extends PanelContainer

@onready var log_box: RichTextLabel = %LogBox
@onready var dice_box: RichTextLabel = %DiceBox
@onready var log_scroll: ScrollContainer = %LogScroll
@onready var dice_scroll: ScrollContainer = %DiceScroll

var spell_names: Dictionary = {}
var collapsed := true
var full_log := ""
var full_dice := ""

func set_spell_names(names: Dictionary) -> void:
	spell_names = names

func _ready() -> void:
	theme_type_variation = &"LogPanel"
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
	_apply_collapsed()

func collapsed_height() -> float:
	var title := get_node_or_null("Box/LogTitle") as Label
	var title_h := 28.0
	if title != null:
		title_h = maxf(title.get_combined_minimum_size().y, 28.0)
	var line_h := 32.0
	if log_box != null:
		line_h = maxf(float(log_box.get_theme_font_size(&"normal_font_size")) + 8.0, 32.0)
	return 12.0 + title_h + 8.0 + line_h * 3.0 + 12.0

func fit_available(width: float, _short: bool, _narrow: bool) -> void:
	custom_minimum_size = Vector2(minf(width, 280.0), collapsed_height() if collapsed else 240.0)
	if log_scroll != null and collapsed:
		log_scroll.custom_minimum_size.y = collapsed_height() - 56.0
	_fit_log_width()
	_scroll_now()

func _toggle_collapsed() -> void:
	collapsed = not collapsed
	_apply_collapsed()
	var host := get_parent()
	if host != null and host.has_method("_layout_hud"):
		host._layout_hud()

func _apply_collapsed() -> void:
	var title := get_node_or_null("Box/LogTitle")
	if title is Label:
		(title as Label).text = "Combat log" if collapsed else "Combat log  ·  hide"
	var dice_title := get_node_or_null("Box/DiceTitle")
	if dice_scroll != null:
		dice_scroll.visible = not collapsed
	if dice_title != null:
		dice_title.visible = not collapsed
	_show_log_text()

func set_logs(combat_lines: Array, dice_entries: Array) -> void:
	var text := ""
	for line in combat_lines:
		text += _display_log_line(str(line)) + "\n"
	full_log = text
	var dice_text := ""
	for entry in dice_entries:
		dice_text += "#%s  %s  %s = %s\n" % [
			entry.get("sequence", 0),
			entry.get("notation", ""),
			str(entry.get("dice", [])),
			entry.get("total", 0)
		]
	full_dice = dice_text
	dice_box.text = dice_text
	_show_log_text()
	_fit_log_width()
	scroll_to_end()

func scroll_to_end() -> void:
	_scroll_now()
	await get_tree().process_frame
	_scroll_now()

func _show_log_text() -> void:
	if log_box == null:
		return
	if collapsed:
		var lines := full_log.strip_edges().split("\n")
		var kept: PackedStringArray = []
		var start := maxi(0, lines.size() - 3)
		for i in range(start, lines.size()):
			if str(lines[i]) != "":
				kept.append(str(lines[i]))
		log_box.text = "\n".join(kept)
	else:
		log_box.text = full_log
	var content_h := log_box.get_content_height()
	if collapsed:
		var line_h := maxf(float(log_box.get_theme_font_size(&"normal_font_size")) + 8.0, 32.0)
		content_h = maxf(content_h, line_h * 3.0)
	log_box.custom_minimum_size.y = content_h
	if dice_box != null:
		dice_box.custom_minimum_size.y = dice_box.get_content_height()

func _fit_log_width() -> void:
	if log_scroll != null and log_box != null:
		var width := maxf(log_scroll.size.x - 8.0, 160.0)
		log_box.custom_minimum_size.x = width
		log_box.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	if dice_scroll != null and dice_box != null:
		var dice_width := maxf(dice_scroll.size.x - 8.0, 140.0)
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
		if collapsed:
			log_scroll.scroll_vertical = 0
		else:
			var bar := log_scroll.get_v_scroll_bar()
			var max_scroll := maxi(0, int(bar.max_value - bar.page))
			log_scroll.scroll_vertical = max_scroll
	if dice_scroll:
		dice_scroll.scroll_vertical = int(dice_scroll.get_v_scroll_bar().max_value)
