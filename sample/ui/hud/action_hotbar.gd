extends PanelContainer

signal action_pressed(action_id: String)
signal save_pressed

@onready var resource_label: Label = %ResourceLabel
@onready var action_row: HBoxContainer = %ActionRow
@onready var spell_row_a: HBoxContainer = %SpellRowA
@onready var spell_row_b: HBoxContainer = %SpellRowB
@onready var common_row: HBoxContainer = %CommonRow
@onready var end_turn_button: Button = %EndTurnButton
@onready var save_button: Button = %SaveButton
@onready var action_pip: Label = %ActionPip
@onready var bonus_pip: Label = %BonusPip
@onready var move_pip: Label = %MovePip
@onready var focus_portrait: TextureRect = %FocusPortrait
@onready var focus_hp: ProgressBar = %FocusHp
@onready var focus_hp_label: Label = %FocusHpLabel

var icons = load("res://ui/icon_map.gd")
var slot_size := 56.0
var last_groups: Dictionary = {}
var last_end_turn := false
var school_cache: Dictionary = {}

const SCHOOL_COLORS := {
	"abjuration": Color(0.45, 0.62, 0.86, 1),
	"conjuration": Color(0.46, 0.72, 0.52, 1),
	"divination": Color(0.72, 0.68, 0.42, 1),
	"enchantment": Color(0.78, 0.48, 0.72, 1),
	"evocation": Color(0.86, 0.46, 0.32, 1),
	"illusion": Color(0.62, 0.52, 0.86, 1),
	"necromancy": Color(0.42, 0.62, 0.48, 1),
	"transmutation": Color(0.78, 0.62, 0.36, 1),
}

func _ready() -> void:
	mouse_filter = Control.MOUSE_FILTER_STOP
	end_turn_button.pressed.connect(func(): action_pressed.emit("end_turn"))
	end_turn_button.icon = icons.texture_for("end_turn")
	end_turn_button.expand_icon = true
	end_turn_button.visible = false
	save_button.visible = false
	save_button.pressed.connect(func(): save_pressed.emit())
	_tween_in()

func _tween_in() -> void:
	modulate.a = 0.0
	var tween := create_tween()
	tween.tween_property(self, "modulate:a", 1.0, 0.16)

func _gui_input(event: InputEvent) -> void:
	if event is InputEventMouseButton:
		accept_event()

func set_focus(actor: Dictionary) -> void:
	if actor.is_empty():
		focus_portrait.texture = null
		focus_hp_label.text = ""
		return
	focus_portrait.texture = icons.crest_for(actor)
	focus_portrait.tooltip_text = str(actor.get("name", actor.get("id", "")))
	var hp := int(actor.get("hp", 0))
	var hp_max: int = maxi(1, int(actor.get("max_hp", 1)))
	focus_hp.max_value = hp_max
	focus_hp.value = clampi(hp, 0, hp_max)
	focus_hp_label.text = "%d/%d" % [hp, hp_max]

func set_resources(text: String) -> void:
	resource_label.text = text
	resource_label.visible = text == "Exploration" or text.begins_with("Waiting")
	resource_label.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	var lower := text.to_lower()
	var exploring := text == "Exploration"
	action_pip.text = "ACTION"
	bonus_pip.text = "BONUS"
	action_pip.modulate = Color(1, 1, 1, 0.45) if exploring or "action ready" not in lower else Color(1, 1, 1, 1)
	bonus_pip.modulate = Color(1, 1, 1, 0.45) if exploring or "bonus ready" not in lower else Color(1, 1, 1, 1)
	var move := "MOVE"
	if "Move " in text:
		move = "MOVE " + text.get_slice("Move ", 1).get_slice(" ", 0)
	move_pip.text = move
	move_pip.modulate = Color(1, 1, 1, 0.45) if exploring else Color(1, 1, 1, 1)

func set_actions(actions: Array) -> void:
	set_groups({"actions": actions, "spells": [], "common": []}, false)

func set_groups(groups: Dictionary, show_end_turn: bool) -> void:
	last_groups = groups.duplicate(true)
	last_end_turn = show_end_turn
	_rebuild_groups()

func fit_available(width: float, short: bool) -> void:
	var next := 56.0
	if width < 1180.0 or short:
		next = 48.0
	if width < 980.0:
		next = 40.0
	if not is_equal_approx(next, slot_size):
		slot_size = next
		if not last_groups.is_empty():
			_rebuild_groups()
	end_turn_button.custom_minimum_size = Vector2(slot_size + 16.0, slot_size + 16.0)
	focus_portrait.custom_minimum_size = Vector2(slot_size + 16.0, slot_size + 16.0)

func end_turn_visible() -> bool:
	return end_turn_button.visible and end_turn_button.is_visible_in_tree()

func has_horizontal_overflow() -> bool:
	return get_combined_minimum_size().x > size.x + 2.0

func _rebuild_groups() -> void:
	var actions: Array = last_groups.get("actions", [])
	var spells: Array = last_groups.get("spells", [])
	var common: Array = last_groups.get("common", [])
	_fill_row(action_row, actions, false)
	var wrap := _should_wrap(actions.size(), spells.size(), common.size())
	if wrap and spells.size() > 1:
		var split := int(ceil(float(spells.size()) / 2.0))
		_fill_row(spell_row_a, spells.slice(0, split), true)
		_fill_row(spell_row_b, spells.slice(split, spells.size()), true)
		spell_row_b.visible = true
	else:
		_fill_row(spell_row_a, spells, true)
		_fill_row(spell_row_b, [], true)
		spell_row_b.visible = false
	_fill_row(common_row, common, false)
	var spell_group := get_node_or_null("Root/Groups/Rows/SpellGroup")
	if spell_group:
		spell_group.visible = spells.size() > 0
	var spell_gap := get_node_or_null("Root/Groups/Rows/SpellGap")
	if spell_gap:
		spell_gap.visible = spells.size() > 0
	var action_group := get_node_or_null("Root/Groups/Rows/ActionGroup")
	if action_group:
		action_group.visible = action_row.get_child_count() > 0
	var action_gap := get_node_or_null("Root/Groups/Rows/ActionGap")
	if action_gap:
		action_gap.visible = action_row.get_child_count() > 0 and (spells.size() > 0 or common_row.get_child_count() > 0)
	var common_group := get_node_or_null("Root/Groups/Rows/CommonGroup")
	if common_group:
		common_group.visible = common_row.get_child_count() > 0
	end_turn_button.visible = last_end_turn

func _should_wrap(action_count: int, spell_count: int, common_count: int) -> bool:
	var chrome := 220.0
	var needed := chrome + float(action_count + spell_count + common_count) * (slot_size + 8.0)
	return needed > size.x and size.x > 64.0

func _fill_row(row: Container, actions: Array, spell_row: bool) -> void:
	for child in row.get_children():
		row.remove_child(child)
		child.free()
	for action in actions:
		var button := Button.new()
		button.theme_type_variation = &"HotbarSlot"
		button.custom_minimum_size = Vector2(slot_size, slot_size)
		button.expand_icon = true
		button.icon = icons.texture_for(str(action.get("id", "")), str(action.get("icon", "spell")))
		button.tooltip_text = icons.tooltip_for(action)
		button.mouse_filter = Control.MOUSE_FILTER_STOP
		var captured := str(action.get("id", ""))
		button.pressed.connect(func(): action_pressed.emit(captured))
		button.pivot_offset = Vector2(slot_size * 0.5, slot_size * 0.5)
		if spell_row:
			var mark := ColorRect.new()
			mark.mouse_filter = Control.MOUSE_FILTER_IGNORE
			mark.color = _school_color(captured)
			mark.set_anchors_preset(Control.PRESET_BOTTOM_WIDE)
			mark.anchor_left = 0.0
			mark.anchor_right = 1.0
			mark.anchor_top = 1.0
			mark.anchor_bottom = 1.0
			mark.offset_left = 4.0
			mark.offset_right = -4.0
			mark.offset_top = -4.0
			mark.offset_bottom = -1.0
			button.add_child(mark)
		row.add_child(button)

func _school_color(action_id: String) -> Color:
	var spell_id := action_id.get_slice(":", 1) if action_id.begins_with("cast:") else action_id
	var school := str(school_cache.get(spell_id, ""))
	if school == "":
		school = _load_school(spell_id)
		school_cache[spell_id] = school
	return SCHOOL_COLORS.get(school, Color(0.62, 0.56, 0.42, 1))

func _load_school(spell_id: String) -> String:
	var slug := spell_id.get_slice(".", 1)
	if slug == "":
		slug = spell_id
	var path := "res://../data/srd51/spells/%s.yaml" % slug
	var fs_path := ProjectSettings.globalize_path("res://").path_join("..").path_join("data").path_join("srd51").path_join("spells").path_join("%s.yaml" % slug)
	if not FileAccess.file_exists(fs_path):
		return ""
	for line in FileAccess.get_file_as_string(fs_path).split("\n"):
		var stripped := line.strip_edges()
		if stripped.begins_with("school:"):
			return stripped.get_slice(":", 1).strip_edges()
	return ""
