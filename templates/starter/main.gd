extends Node3D

func _ready() -> void:
	var smoke := "--smoke" in OS.get_cmdline_user_args() or "--smoke" in OS.get_cmdline_args()
	var result := _boot()
	if smoke:
		if result:
			print("STARTER_SMOKE_OK")
			get_tree().quit(0)
		else:
			printerr("STARTER_SMOKE_FAIL")
			get_tree().quit(1)
	elif not result:
		printerr("starter boot failed")

func _boot() -> bool:
	var game_root := ProjectSettings.globalize_path("res://")
	var hexcore_root := OS.get_environment("HEXCORE_ROOT")
	if hexcore_root == "":
		hexcore_root = game_root.path_join("../..")
	var data_root := OS.get_environment("HEXCORE_DATA_ROOT")
	if data_root == "":
		data_root = hexcore_root.path_join("data")
	OS.set_environment("HEXCORE_GAME_ROOT", game_root)
	OS.set_environment("HEXCORE_ASSET_ROOT", game_root)
	OS.set_environment("HEXCORE_SCHEMA_ROOT", hexcore_root.path_join("schemas/v1"))
	OS.set_environment("HEXCORE_DATA_ROOT", data_root)

	var loaded: Dictionary = Hexcore.packs.load_content(game_root, data_root, "/tmp/hexcore-starter-cache")
	if not bool(loaded.get("ok", false)):
		printerr("load_content failed: ", loaded)
		return false

	var started: Dictionary = Hexcore.combat.start_encounter(
		data_root, "srd51/encounters/sample_exploration.yaml", 7)
	if not bool(started.get("ok", false)):
		printerr("start_encounter failed: ", started)
		return false

	var moved: Dictionary = Hexcore.combat.submit_explore_move("fighter", "player-1", 22.0, 12.0)
	if not bool(moved.get("ok", false)):
		printerr("explore move failed: ", moved)
		return false
	Hexcore.combat.advance_exploration(0.25)

	var trigger := get_node_or_null("Area/Ambush")
	if trigger == null or not trigger.has_method("fire"):
		printerr("encounter trigger missing")
		return false
	trigger.fire()

	var grid := get_node_or_null("Area/CombatGrid")
	if grid != null and grid.has_method("derive_from_bounds"):
		grid.derive_from_bounds()

	var state: Dictionary = Hexcore.combat.get_state()
	var mode := str(state.get("mode", ""))
	if mode != "combat":
		printerr("expected combat after trigger, got ", mode)
		return false
	return true
