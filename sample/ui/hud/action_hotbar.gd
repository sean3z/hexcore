extends PanelContainer

signal action_pressed(action_id: String)
signal save_pressed

@onready var resource_label: Label = %ResourceLabel
@onready var action_grid: HBoxContainer = %ActionGrid
@onready var spell_grid: HBoxContainer = %SpellGrid
@onready var common_grid: HBoxContainer = %CommonGrid
@onready var end_turn_button: Button = %EndTurnButton
@onready var save_button: Button = %SaveButton
@onready var action_pip: Label = %ActionPip
@onready var bonus_pip: Label = %BonusPip
@onready var move_pip: Label = %MovePip
@onready var focus_portrait: TextureRect = %FocusPortrait
@onready var focus_hp: ProgressBar = %FocusHp
@onready var focus_hp_label: Label = %FocusHpLabel

const SLOT := 48.0
const ROW_GAP := 8.0
const GRID_H := SLOT * 2.0 + ROW_GAP
const PAGE_W := 22.0
const COL_W := SLOT + 8.0

var icons = load("res://ui/icon_map.gd")
var slot_size := SLOT
var last_groups: Dictionary = {}
var last_end_turn := false
var school_cache: Dictionary = {}
var pages := {"actions": 0, "spells": 0, "common": 0}
var columns := {"actions": 4, "spells": 4, "common": 5}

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
	_wire_pager("ActionPrev", "actions", -1)
	_wire_pager("ActionNext", "actions", 1)
	_wire_pager("SpellPrev", "spells", -1)
	_wire_pager("SpellNext", "spells", 1)
	_wire_pager("CommonPrev", "common", -1)
	_wire_pager("CommonNext", "common", 1)
	_tween_in()

func _wire_pager(node_name: String, group: String, step: int) -> void:
	var button := find_child(node_name, true, false) as Button
	if button == null:
		return
	button.pressed.connect(func():
		pages[group] = int(pages.get(group, 0)) + step
		_rebuild_groups()
	)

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
	resource_label.visible = false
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

func fit_available(width: float, _short: bool) -> void:
	slot_size = SLOT
	var actions: Array = last_groups.get("actions", [])
	var spells: Array = last_groups.get("spells", [])
	var common: Array = last_groups.get("common", [])
	var need := {
		"actions": int(ceil(float(actions.size()) / 2.0)) if actions.size() > 0 else 0,
		"spells": int(ceil(float(spells.size()) / 2.0)) if spells.size() > 0 else 0,
		"common": int(ceil(float(common.size()) / 2.0)) if common.size() > 0 else 0,
	}
	var chrome := 88.0 + 168.0 + 36.0
	var usable := maxf(width - chrome, COL_W * 3.0)
	var budget := usable
	for _pass in range(2):
		var pager_w := 0.0
		for group in ["actions", "spells", "common"]:
			if int(columns.get(group, 0)) > 0 and int(need[group]) > int(columns.get(group, 0)):
				pager_w += PAGE_W * 2.0
		budget = maxf(usable - pager_w, COL_W * 3.0)
		_allocate_columns(need, budget)
	end_turn_button.custom_minimum_size = Vector2(SLOT + 8.0, GRID_H)
	focus_portrait.custom_minimum_size = Vector2(56.0, 56.0)
	if not last_groups.is_empty():
		_rebuild_groups()

func _allocate_columns(need: Dictionary, budget: float) -> void:
	var names: Array = []
	var total_need := 0
	for group in ["actions", "spells", "common"]:
		columns[group] = 0
		if int(need[group]) > 0:
			names.append(group)
			total_need += int(need[group])
	if names.is_empty():
		return
	var available := maxi(names.size(), int(floor(budget / COL_W)))
	if total_need <= available:
		for group in names:
			columns[group] = int(need[group])
		return
	var remaining := available
	for group in names:
		columns[group] = 1
		remaining -= 1
	while remaining > 0:
		var grew := false
		for group in names:
			if remaining <= 0:
				break
			if int(columns[group]) < int(need[group]):
				columns[group] = int(columns[group]) + 1
				remaining -= 1
				grew = true
		if not grew:
			break

func end_turn_visible() -> bool:
	return end_turn_button.visible and end_turn_button.is_visible_in_tree()

func has_horizontal_overflow() -> bool:
	return get_combined_minimum_size().x > size.x + 2.0

func _rebuild_groups() -> void:
	var actions: Array = last_groups.get("actions", [])
	var spells: Array = last_groups.get("spells", [])
	var common: Array = last_groups.get("common", [])
	_fill_grid(action_grid, actions, false, "actions", int(columns.get("actions", 0)))
	_fill_grid(spell_grid, spells, true, "spells", int(columns.get("spells", 0)))
	_fill_grid(common_grid, common, false, "common", int(columns.get("common", 0)))
	_set_group_visible("ActionGroup", "ActionGap", actions.size() > 0, spells.size() > 0 or common.size() > 0)
	_set_group_visible("SpellGroup", "SpellGap", spells.size() > 0, common.size() > 0)
	var common_group := get_node_or_null("Root/Groups/Rows/CommonGroup")
	if common_group:
		common_group.visible = common.size() > 0
	end_turn_button.visible = last_end_turn

func _set_group_visible(group_name: String, gap_name: String, shown: bool, gap_shown: bool) -> void:
	var group := get_node_or_null("Root/Groups/Rows/%s" % group_name)
	if group:
		group.visible = shown
	var gap := get_node_or_null("Root/Groups/Rows/%s" % gap_name)
	if gap:
		gap.visible = shown and gap_shown

func _fill_grid(grid: HBoxContainer, actions: Array, spell_row: bool, group: String, col_count: int) -> void:
	if grid == null:
		return
	for child in grid.get_children():
		grid.remove_child(child)
		child.free()
	if actions.is_empty() or col_count <= 0:
		_set_pager(group, 0, 1)
		return
	var page_size := col_count * 2
	var page_count := maxi(1, int(ceil(float(actions.size()) / float(page_size))))
	var page := clampi(int(pages.get(group, 0)), 0, page_count - 1)
	pages[group] = page
	var start := page * page_size
	var shown: Array = actions.slice(start, mini(actions.size(), start + page_size))
	var shown_cols := maxi(1, int(ceil(float(shown.size()) / 2.0)))
	for col in range(shown_cols):
		var column := VBoxContainer.new()
		column.theme_type_variation = &"HotbarColumn"
		for row in range(2):
			var index := col * 2 + row
			if index < shown.size():
				column.add_child(_make_slot(shown[index], spell_row))
			else:
				var spacer := Control.new()
				spacer.custom_minimum_size = Vector2(SLOT, SLOT)
				spacer.mouse_filter = Control.MOUSE_FILTER_IGNORE
				column.add_child(spacer)
		grid.add_child(column)
	_set_pager(group, page, page_count)

func _set_pager(group: String, page: int, page_count: int) -> void:
	var prefix := "Action"
	if group == "spells":
		prefix = "Spell"
	elif group == "common":
		prefix = "Common"
	var prev := find_child(prefix + "Prev", true, false) as Button
	var next := find_child(prefix + "Next", true, false) as Button
	var overflow := page_count > 1
	if prev != null:
		prev.visible = overflow
		prev.disabled = page <= 0
	if next != null:
		next.visible = overflow
		next.disabled = page >= page_count - 1

func _make_slot(action: Dictionary, spell_row: bool) -> Button:
	var button := Button.new()
	button.theme_type_variation = &"HotbarSlot"
	button.custom_minimum_size = Vector2(SLOT, SLOT)
	button.expand_icon = true
	button.icon = icons.texture_for(str(action.get("id", "")), str(action.get("icon", "spell")))
	button.tooltip_text = icons.tooltip_for(action)
	button.mouse_filter = Control.MOUSE_FILTER_STOP
	var captured := str(action.get("id", ""))
	button.pressed.connect(func(): action_pressed.emit(captured))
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
	return button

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
	var fs_path := ProjectSettings.globalize_path("res://").path_join("..").path_join("data").path_join("srd51").path_join("spells").path_join("%s.yaml" % slug)
	if not FileAccess.file_exists(fs_path):
		return ""
	for line in FileAccess.get_file_as_string(fs_path).split("\n"):
		var stripped := line.strip_edges()
		if stripped.begins_with("school:"):
			return stripped.get_slice(":", 1).strip_edges()
	return ""
