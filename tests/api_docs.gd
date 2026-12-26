extends SceneTree

func _init() -> void:
	var classes := [
		"Hexcore",
		"HexcoreDice",
		"HexcoreCreator",
		"HexcoreEncounter",
		"HexcorePack",
		"HexcoreAssets",
		"HexcoreSession",
		"HexcoreArea",
		"HexcoreSpawnPoint",
		"HexcoreActorSpawn",
		"HexcoreEncounterTrigger",
		"HexcoreDoor",
		"HexcoreAreaLink",
		"HexcoreCombatGrid",
	]
	for registered_class in classes:
		if not ClassDB.class_exists(registered_class):
			printerr("API_DOCS_FAIL missing class ", registered_class)
			quit(1)
			return
		print("CLASS ", registered_class)
		for method in ClassDB.class_get_method_list(registered_class, true):
			var method_name := str(method.get("name", ""))
			if method_name.begins_with("_"):
				continue
			print("METHOD ", registered_class, " ", method_name)
		for signal_info in ClassDB.class_get_signal_list(registered_class, true):
			var signal_name := str(signal_info.get("name", ""))
			if signal_name.begins_with("_"):
				continue
			print("SIGNAL ", registered_class, " ", signal_name)
	print("API_DOCS_DUMP_OK")
	quit(0)
