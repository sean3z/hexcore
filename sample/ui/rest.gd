extends PanelContainer

signal ready_requested
signal decline_requested
signal cancel_requested
signal hit_dice_requested(choices: Dictionary)

@onready var title_label: Label = %TitleLabel
@onready var status_label: Label = %StatusLabel
@onready var body: VBoxContainer = %Body
@onready var ready_button: Button = %ReadyButton
@onready var decline_button: Button = %DeclineButton
@onready var cancel_button: Button = %CancelButton
@onready var confirm_button: Button = %ConfirmButton

var rest: Dictionary = {}
var owned: Array = []
var party: Array = []
var spins: Dictionary = {}

func _ready() -> void:
	mouse_filter = Control.MOUSE_FILTER_STOP
	ready_button.pressed.connect(func(): ready_requested.emit())
	decline_button.pressed.connect(func(): decline_requested.emit())
	cancel_button.pressed.connect(func(): cancel_requested.emit())
	confirm_button.pressed.connect(_on_confirm)

func show_rest(rest_state: Dictionary, actors: Array, player_id: String, is_host: bool) -> void:
	rest = rest_state
	owned = []
	party = []
	for actor in actors:
		if str(actor.get("side", "")) != "party":
			continue
		party.append(actor)
		if str(actor.get("player_id", "")) == player_id or str(actor.get("player_id", "")) == "":
			owned.append(actor)
	visible = bool(rest.get("active", false))
	if not visible:
		return
	var kind := str(rest.get("kind", "short"))
	var phase := str(rest.get("phase", ""))
	title_label.text = tr("Short rest") if kind == "short" else "Long rest"
	_rebuild(phase, player_id, is_host)
	call_deferred("_fit_to_content")

func _rebuild(phase: String, player_id: String, is_host: bool) -> void:
	for child in body.get_children():
		child.queue_free()
	spins.clear()
	ready_button.visible = phase == "ready"
	decline_button.visible = phase == "ready"
	cancel_button.visible = is_host
	confirm_button.visible = phase == "hit_dice"
	if phase == "ready":
		status_label.text = tr("Waiting for every player to accept the rest.")
		var ready: Array = rest.get("ready_players", [])
		var waiting: Array = rest.get("waiting_players", [])
		var ready_label := Label.new()
		ready_label.text = "Ready: %s" % _player_names(ready)
		body.add_child(ready_label)
		var wait_label := Label.new()
		wait_label.text = "Waiting: %s" % _player_names(waiting)
		body.add_child(wait_label)
		ready_button.disabled = ready.has(player_id)
		return
	status_label.text = tr("Choose how many Hit Dice each of your characters spends.")
	var rows: Array = rest.get("hit_dice", [])
	for actor in owned:
		var remaining := int(actor.get("hit_dice", 0))
		var submitted := false
		for row in rows:
			if str(row.get("actor_id", "")) == str(actor.get("id", "")):
				remaining = int(row.get("remaining", remaining))
				submitted = bool(row.get("submitted", false))
		var line := HBoxContainer.new()
		var name_label := Label.new()
		name_label.text = "%s (%d left)" % [str(actor.get("name", actor.get("id", ""))), remaining]
		name_label.size_flags_horizontal = Control.SIZE_EXPAND_FILL
		line.add_child(name_label)
		var spin := SpinBox.new()
		spin.min_value = 0
		spin.max_value = remaining
		spin.step = 1
		spin.value = 0
		spin.editable = not submitted
		line.add_child(spin)
		body.add_child(line)
		spins[str(actor.get("id", ""))] = spin
		if submitted:
			var done := Label.new()
			done.text = "%s already chose." % str(actor.get("name", actor.get("id", "")))
			body.add_child(done)

func _player_names(player_ids: Array) -> String:
	if player_ids.is_empty():
		return "none"
	var names: PackedStringArray = PackedStringArray()
	for player_id in player_ids:
		names.append(_character_names_for(str(player_id)))
	return ", ".join(names)

func _character_names_for(player_id: String) -> String:
	var names: PackedStringArray = PackedStringArray()
	for actor in party:
		if str(actor.get("player_id", "")) == player_id:
			names.append(str(actor.get("name", actor.get("id", player_id))))
	if names.is_empty() and player_id != "":
		for actor in party:
			if str(actor.get("player_id", "")) == "":
				names.append(str(actor.get("name", actor.get("id", player_id))))
				break
	if names.is_empty():
		return player_id
	return ", ".join(names)

func _fit_to_content() -> void:
	custom_minimum_size = Vector2(400, 0)
	reset_size()
	var fitted := get_combined_minimum_size()
	fitted.x = maxf(fitted.x, 400.0)
	fitted.y = maxf(fitted.y, 1.0)
	custom_minimum_size = fitted
	offset_left = -fitted.x * 0.5
	offset_right = fitted.x * 0.5
	offset_top = -fitted.y * 0.5
	offset_bottom = fitted.y * 0.5
	size = fitted

func _on_confirm() -> void:
	var choices := {}
	for actor_id in spins.keys():
		choices[actor_id] = int(spins[actor_id].value)
	hit_dice_requested.emit(choices)
