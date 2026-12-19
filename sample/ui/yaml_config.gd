extends RefCounted

static func load_map(path: String) -> Dictionary:
	var values := {}
	var resolved := ProjectSettings.globalize_path(path)
	if not FileAccess.file_exists(resolved):
		return values
	for line in FileAccess.get_file_as_string(resolved).split("\n"):
		var trimmed := line.strip_edges()
		if trimmed == "" or trimmed.begins_with("#") or not trimmed.contains(":"):
			continue
		if trimmed.begins_with("- "):
			continue
		var key := trimmed.get_slice(":", 0).strip_edges()
		var value := trimmed.substr(trimmed.find(":") + 1).strip_edges()
		if value.begins_with("\"") and value.ends_with("\"") and value.length() >= 2:
			value = value.substr(1, value.length() - 2)
		values[key] = value
	return values

static func load_slots(path: String) -> Array:
	var slots: Array = []
	var resolved := ProjectSettings.globalize_path(path)
	if not FileAccess.file_exists(resolved):
		return slots
	var current := {}
	for line in FileAccess.get_file_as_string(resolved).split("\n"):
		var trimmed := line.strip_edges()
		if trimmed.begins_with("- id:"):
			if not current.is_empty():
				slots.append(current)
			current = {"id": trimmed.substr(trimmed.find(":") + 1).strip_edges()}
		elif trimmed.begins_with("scene:") and not current.is_empty():
			current["scene"] = trimmed.substr(trimmed.find(":") + 1).strip_edges()
		elif trimmed.begins_with("title:") and not current.is_empty():
			current["title"] = trimmed.substr(trimmed.find(":") + 1).strip_edges()
	if not current.is_empty():
		slots.append(current)
	return slots
