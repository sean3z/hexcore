# Hexcore API

The Hexcore API is 0.x and unstable. Method names and signals can change
until the consumer campaign proves them.

`Hexcore` is an engine singleton. `rules` and `party` are the same creator.
`content` and `packs` are the same pack object. `areas` and `saves` act on
the live combat session.

## Hexcore.dice

- `set_seed(seed)`
- `get_seed()`
- `roll(notation)`
- `get_log_size()`
- `clear_log()`

## Hexcore.rules and Hexcore.party

- `load_catalog(data_root, seed)`
- `list_races()`
- `list_classes()`
- `list_backgrounds()`
- `get_race(race_id)`
- `get_class(class_id)`
- `get_background(background_id)`
- `list_spells(class_id, spell_level)`
- `get_spell(spell_id)`
- `roll_ability_scores()`
- `validate_draft(draft)`
- `build_character(draft)`
- `award_xp(sheet, xp)`
- `validate_level_up(sheet, choice)`
- `apply_level_up(sheet, choice)`
- `sheet_to_json(sheet)`
- `sheet_from_json(json)`
- `save_sheet(sheet, path)`
- `load_sheet(path)`
- `draft_to_json(draft)`
- `xp_for_level(level)`
- `feats_enabled()`
- `multiclassing_enabled()`

Signals: `quest_started`, `quest_advanced`, `quest_completed`,
`rest_started`, `rest_completed`.

## Hexcore.combat, Hexcore.areas, and Hexcore.saves

- `start_encounter(data_root, encounter_path, seed)`
- `start_campaign(data_root, campaign_path, seed)`
- `continue_game(data_root, save_path, seed)`
- `save_game(path)`
- `load_game(path)`
- `has_campaign()`
- `claim_xp()`
- `apply_party_sheets(paths)`
- `apply_leveled_sheet(actor_id, sheet_json)`
- `get_state()`
- `get_reachable(actor_id)`
- `submit_move(actor_id, x, y)`
- `submit_explore_move(actor_id, player_id, x_feet, y_feet)`
- `submit_attack(actor_id, target_id, attack_name)`
- `submit_cast(actor_id, spell_id, target_id, aim_x, aim_y)`
- `submit_cast_slot(actor_id, spell_id, target_id, aim_x, aim_y, slot_level)`
- `submit_simple(actor_id, action)`
- `submit_intent_dict(intent)`
- `force_door(door_id, method, actor_id)`
- `set_connected_players(players, host_player_id)`
- `submit_reaction(actor_id, accept)`
- `get_cover(attacker_id, target_id)`
- `submit_select_leader(actor_id, player_id)`
- `submit_claim(actor_id, player_id)`
- `advance_exploration(seconds)`
- `run_ai()`
- `get_combat_log()`
- `get_dice_log()`
- `get_gameplay_events()`
- `get_spell_events()`
- `get_linger_zones()`
- `resolve_spell_vfx(spell_id)`
- `spell_area_cells(spell_id, origin_x, origin_y, aim_x, aim_y)`
- `resolve_sound(event)`
- `registered_areas()`
- `fire_trigger(trigger_id, detail)`
- `open_door(door_id)`
- `close_door(door_id)`
- `request_transition(link_id, target_area)`
- `start_in_place_combat(reason, radius_feet)`
- `derive_grid(min_x, min_z, max_x, max_z)`

Combat signals: `started`, `ended`, `turn_started`.

Area signals: `trigger_fired`, `door_opened`, `door_closed`,
`dialogue_started`, `transition_requested`.

## Hexcore.packs and Hexcore.content

- `discover(search_dirs)`
- `read_pack(pack_path)`
- `mount(game_root, pack_path, cache_dir)`
- `load_content(game_root, data_root, cache_dir)`
- `lint_pack(game_root, pack_path)`
- `set_active(pack_path)`
- `get_active()`
- `get_mount()`
- `play_data_root(data_root)`
- `game_version()`
- `protocol_version()`
- `resolve_model(model_path)`
- `pck_contains_scripts(pck_path)`
- `validate_pck(pck_path)`
- `validate_map_scene(scene_path, pack_root, shipped_root)`
- `load_sound_map(data_root)`
- `resolve_sound(event)`
- `pack_handshake_error(client_packs)`

## Hexcore.assets

- `resolve(asset_id)`
- `resolve_model(model_id)`
- `resolve_icon(kind, asset_id)`
- `find_missing()`

## Hexcore.net

- `start_host(data_root, seed, max_players)`
- `start_host_encounter(data_root, encounter_path, seed, max_players)`
- `start_host_campaign(data_root, campaign_path, seed, max_players)`
- `save_game(path)`
- `load_game(path)`
- `join_player(display_name, rejoin_token)`
- `claim(player_id, actor_id)`
- `submit_character(player_id, actor_id, draft_json)`
- `set_ready(player_id, ready)`
- `submit_intent(player_id, intent)`
- `disconnect_player(player_id)`
- `tick(seconds)`
- `get_view_state(player_id)`
- `get_lobby()`
- `encode_snapshot(player_id)`
- `encode_delta(player_id)`
- `encode_hello(display_name, rejoin_token)`
- `encode_welcome(player_id, slot, rejoin_token, max_players)`
- `encode_claim(actor_id)`
- `encode_submit_character(actor_id, draft_json)`
- `encode_ready(ready)`
- `encode_intent(intent)`
- `decode_message(bytes)`
- `handle_client_bytes(player_id, bytes)`
- `is_playing()`
- `is_paused()`
- `get_host_player_id()`
- `get_max_players()`
- `drain_outbox(player_id)`

## Area nodes

- `HexcoreArea`: `area_id`, `bounds_min`, `bounds_max`, `register_with_areas()`
- `HexcoreSpawnPoint`: `spawn_id`, `party_spawn`
- `HexcoreActorSpawn`: `actor_id`, `creature_id`, `side`
- `HexcoreEncounterTrigger`: `trigger_id`, `radius_feet`, `fire()`
- `HexcoreDoor`: `door_id`, `open`, `open_door()`, `close_door()`
- `HexcoreAreaLink`: `link_id`, `target_area`, `target_spawn`, `request_transition()`
- `HexcoreCombatGrid`: `bounds_min`, `bounds_max`, `derive_from_bounds()`,
  `derive_from_navmesh(samples)`, `get_width()`, `get_height()`, `snap_feet(feet)`
