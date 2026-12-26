extends PanelContainer

@onready var log_box: RichTextLabel = %LogBox
@onready var dice_box: RichTextLabel = %DiceBox
@onready var log_scroll: ScrollContainer = %LogScroll
@onready var dice_scroll: ScrollContainer = %DiceScroll
@onready var log_toggle: Button = %LogToggle

var spell_names: Dictionary = {}
var collapsed := true
var full_log := ""
var full_dice := ""

func set_spell_names(names: Dictionary) -> void:
	spell_names = names

func _ready() -> void:
	theme_type_variation = &"LogPanel"
	var title := get_node_or_null("Box/Header/LogTitle")
	if title is Label:
		(title as Label).clip_text = false
	if log_toggle != null:
		log_toggle.pressed.connect(_toggle_collapsed)
	if log_box != null:
		log_box.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
		log_box.scroll_active = false
	if dice_box != null:
		dice_box.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
		dice_box.bbcode_enabled = false
	_apply_collapsed()

func collapsed_height() -> float:
	var title := get_node_or_null("Box/Header") as Control
	var title_h := 28.0
	if title != null:
		title_h = maxf(title.get_combined_minimum_size().y, 28.0)
	var line_h := 32.0
	if log_box != null:
		line_h = maxf(float(log_box.get_theme_font_size(&"normal_font_size")) + 8.0, 32.0)
	return 12.0 + title_h + 8.0 + line_h * 3.0 + 12.0

func expanded_height() -> float:
	var view_h := get_viewport_rect().size.y
	return clampf(view_h * 0.45, 240.0, maxf(view_h - 220.0, 240.0))

func fit_available(width: float, _short: bool, _narrow: bool) -> void:
	custom_minimum_size = Vector2(minf(width, 280.0), collapsed_height() if collapsed else expanded_height())
	if log_scroll != null and collapsed:
		log_scroll.custom_minimum_size.y = collapsed_height() - 56.0
		if dice_scroll != null:
			dice_scroll.custom_minimum_size.y = 0.0
	elif not collapsed:
		var panel_h := expanded_height()
		if log_scroll != null:
			log_scroll.custom_minimum_size.y = maxf(96.0, panel_h * 0.42)
		if dice_scroll != null:
			dice_scroll.custom_minimum_size.y = maxf(88.0, panel_h * 0.34)
	_fit_log_width()
	_scroll_now()

func _toggle_collapsed() -> void:
	collapsed = not collapsed
	_apply_collapsed()
	var host := get_parent()
	if host != null and host.has_method("_layout_hud"):
		host._layout_hud()

func _apply_collapsed() -> void:
	var title := get_node_or_null("Box/Header/LogTitle")
	if title is Label:
		(title as Label).text = "Combat log"
	if log_toggle != null:
		log_toggle.text = "▴" if collapsed else "▾"
		log_toggle.tooltip_text = "Expand combat log" if collapsed else "Collapse combat log"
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
	full_dice = _format_dice_history(dice_entries)
	if dice_box != null:
		dice_box.text = full_dice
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
		dice_box.custom_minimum_size.y = maxf(dice_box.get_content_height(), 32.0)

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

func _format_dice_history(entries: Array) -> String:
	var lines: PackedStringArray = []
	var index := 0
	while index < entries.size():
		var entry: Dictionary = entries[index]
		var group := int(entry.get("group", 0))
		var chunk: Array = [entry]
		index += 1
		if group > 0:
			while index < entries.size() and int(entries[index].get("group", 0)) == group:
				chunk.append(entries[index])
				index += 1
		var parts: PackedStringArray = []
		for item in chunk:
			parts.append(_format_dice_entry(item, true))
		lines.append(" · ".join(parts))
	return "\n".join(lines)

func _format_dice_entry(entry: Dictionary, include_outcome: bool = true) -> String:
	var label := str(entry.get("label", ""))
	var notation := _bare_notation(str(entry.get("notation", "")))
	var faces: Array = entry.get("dice", [])
	var dropped: Array = entry.get("dropped", [])
	var face_bits: PackedStringArray = []
	for face in faces:
		face_bits.append(str(face))
	for face in dropped:
		face_bits.append("%s dropped" % str(face))
	var text := ""
	if label != "":
		text += label + " "
	text += notation
	var mode := str(entry.get("mode", "normal"))
	if mode == "advantage" or mode == "disadvantage":
		text += " " + mode
	if not face_bits.is_empty():
		text += " [" + ", ".join(face_bits) + "]"
	var modifier := int(entry.get("modifier", 0))
	if modifier > 0:
		text += " +%d" % modifier
	elif modifier < 0:
		text += " %d" % modifier
	text += " = %s" % str(entry.get("total", 0))
	if include_outcome:
		var outcome := str(entry.get("outcome", ""))
		if outcome != "":
			text += " " + outcome
		var damage_type := str(entry.get("damage_type", ""))
		if damage_type != "" and label.to_lower().contains("damage"):
			text += " " + damage_type
		var mitigation := str(entry.get("mitigation", ""))
		if mitigation != "":
			text += " " + mitigation
	return text.strip_edges()

func _bare_notation(notation: String) -> String:
	var text := notation.replace(" adv", "").replace(" dis", "")
	var die := text.find("d")
	if die < 0:
		return text
	var plus := text.find("+", die)
	var minus := text.find("-", die)
	var cut := -1
	if plus >= 0:
		cut = plus
	if minus >= 0 and (cut < 0 or minus < cut):
		cut = minus
	if cut >= 0:
		return text.substr(0, cut)
	return text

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
	if dice_scroll and dice_box != null:
		var content_h := maxf(dice_box.get_content_height(), 32.0)
		dice_box.custom_minimum_size.y = content_h
		var page := dice_scroll.size.y
		if content_h <= page + 2.0:
			dice_scroll.scroll_vertical = 0
		else:
			dice_scroll.scroll_vertical = maxi(0, int(content_h - page))
