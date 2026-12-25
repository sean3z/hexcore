extends "res://main_hud.gd"

# Co-op lobby, transport, session sync, and rejoin.

func _parse_coop_args() -> void:
	var args := OS.get_cmdline_user_args()
	var i := 0
	while i < args.size():
		var arg := str(args[i])
		if arg == "--host" or arg == "--coop-host":
			coop = true
			coop_role = "host"
		elif arg == "--join" or arg == "--coop-join":
			coop = true
			coop_role = "client"
			if i + 1 < args.size() and not str(args[i + 1]).begins_with("--"):
				i += 1
				var spec := str(args[i])
				if spec.contains(":"):
					coop_address = spec.get_slice(":", 0)
					coop_port = int(spec.get_slice(":", 1))
				else:
					coop_address = spec
		elif arg == "--port" and i + 1 < args.size():
			i += 1
			coop_port = int(args[i])
		elif arg == "--coop-party-smoke" and i + 1 < args.size():
			coop = true
			coop_role = args[i + 1]
			coop_party_smoke = true
		elif arg == "--coop-smoke" and i + 1 < args.size():
			i += 1
			coop = true
			coop_smoke = true
			coop_role = str(args[i])
		elif arg == "--coop-campaign-smoke" and i + 1 < args.size():
			i += 1
			coop = true
			coop_campaign_smoke = true
			coop_role = str(args[i])
		elif arg == "--coop-quest-smoke" and i + 1 < args.size():
			i += 1
			coop = true
			coop_quest_smoke = true
			coop_role = str(args[i])
		elif arg == "--coop-shot" and i + 1 < args.size():
			i += 1
			coop = true
			coop_role = str(args[i])
			coop_smoke = true
		elif arg.begins_with("--rejoin="):
			rejoin_token = arg.get_slice("=", 1)
		i += 1








func _send_table_message(tag: String, text: String) -> void:
	var bytes := PackedByteArray()
	bytes.append_array(tag.to_ascii_buffer())
	bytes.append(0)
	bytes.append_array(text.to_utf8_buffer())
	if coop_role == "host":
		_relay_table_message(bytes)
	elif transport != null:
		transport.send_to_host(bytes)








func _coop_process(delta: float) -> void:
	if coop_role == "host" and session != null:
		if session.is_playing():
			session.tick(delta)
			_broadcast_views()
			if Time.get_ticks_msec() - last_host_save_ms > 2000:
				last_host_save_ms = Time.get_ticks_msec()
				_persist_campaign_save()
		_refresh(false)
	elif coop_role == "client" and not client_state.is_empty():
		_refresh(false)






