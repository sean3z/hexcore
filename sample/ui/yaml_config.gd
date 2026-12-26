extends RefCounted

static func _strip_comment(line: String) -> String:
	var in_quote := false
	for i in line.length():
		var ch := line[i]
		if ch == "\"":
			in_quote = not in_quote
		elif ch == "#" and not in_quote:
			return line.substr(0, i)
	return line

static func parse_bool(text: String) -> Variant:
	var value := text.strip_edges().to_lower()
	if value == "true" or value == "1":
		return true
	if value == "false" or value == "0":
		return false
	return null

static func parse_int(text: String) -> Variant:
	var value := text.strip_edges()
	if value.is_valid_int():
		return int(value)
	return null

static func parse_float(text: String) -> Variant:
	var value := text.strip_edges()
	if value.is_valid_float() or value.is_valid_int():
		var number := float(value)
		if is_finite(number):
			return number
	return null

static func coerce_value(text: String) -> Variant:
	var value := text.strip_edges()
	if value.begins_with("\"") and value.ends_with("\"") and value.length() >= 2:
		return value.substr(1, value.length() - 2)
	var as_bool: Variant = parse_bool(value)
	if as_bool != null and (value.to_lower() == "true" or value.to_lower() == "false"):
		return as_bool
	if value.is_valid_int():
		return int(value)
	if value.is_valid_float():
		var number := float(value)
		if is_finite(number):
			return number
		push_error("YAML number is not finite: %s" % value)
		return null
	var lowered := value.to_lower()
	var looks_numeric := value.is_valid_int() or value.is_valid_float() or lowered in ["nan", "inf", "-inf", "+inf"]
	if not looks_numeric and value.length() > 0:
		var first := value[0]
		looks_numeric = first == "+" or first == "-" or first == "." or (first >= "0" and first <= "9")
	if looks_numeric:
		push_error("YAML value is not a valid number: %s" % value)
		return null
	return value

static func readable_path(path: String) -> String:
	if FileAccess.file_exists(path):
		return path
	var resolved := ProjectSettings.globalize_path(path)
	if resolved != "" and FileAccess.file_exists(resolved):
		return resolved
	return ""

static func load_map(path: String) -> Dictionary:
	var values := {}
	var resolved := readable_path(path)
	if resolved == "":
		return values
	var line_no := 0
	for raw in FileAccess.get_file_as_string(resolved).split("\n"):
		line_no += 1
		var trimmed := _strip_comment(raw).strip_edges()
		if trimmed == "" or not trimmed.contains(":"):
			continue
		if trimmed.begins_with("- "):
			continue
		var key := trimmed.get_slice(":", 0).strip_edges()
		var value := trimmed.substr(trimmed.find(":") + 1).strip_edges()
		var coerced: Variant = coerce_value(value)
		if coerced == null:
			push_error("%s:%d: invalid YAML value for %s" % [path, line_no, key])
			continue
		values[key] = coerced
	return values

static func as_float(values: Dictionary, key: String, fallback: float, min_value: float = -INF, max_value: float = INF) -> float:
	if not values.has(key):
		return fallback
	var parsed: Variant = parse_float(str(values[key]))
	if parsed == null:
		push_error("YAML field %s must be a finite number" % key)
		return fallback
	var number := float(parsed)
	if number < min_value or number > max_value:
		push_error("YAML field %s is out of range" % key)
		return fallback
	return number

static func as_int(values: Dictionary, key: String, fallback: int, min_value: int = -2147483648, max_value: int = 2147483647) -> int:
	if not values.has(key):
		return fallback
	var parsed: Variant = parse_int(str(values[key]))
	if parsed == null:
		push_error("YAML field %s must be an integer" % key)
		return fallback
	var number := int(parsed)
	if number < min_value or number > max_value:
		push_error("YAML field %s is out of range" % key)
		return fallback
	return number

static func load_slots(path: String) -> Array:
	var slots: Array = []
	var resolved := readable_path(path)
	if resolved == "":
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
