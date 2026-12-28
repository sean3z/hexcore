# Hexcore API

The Hexcore API is 0.x and unstable. Method names and signals can change
until the consumer campaign proves them.

`Hexcore` is an engine singleton. `rules` and `party` are the same creator.
`content` and `packs` are the same pack object. `combat`, `areas`, and
`saves` are the same live encounter object, so each of those sub-objects
exposes the full encounter method and signal list.

The lists below are the registered bindings. A ctest check compares this
file with the live ClassDB methods and signals.

## 0.x changes

- `start_combat_sample(data_root, seed)` is a deprecated alias of
  `start_default_combat(data_root, seed)`.
- `start_sample(data_root, seed)` remains as a deprecated alias. It still
  asks the caller to use `start_campaign` with an explicit path.
- `Hexcore.packs.resolve_model` now names its argument `model_id`. The
  method still accepts an id or a path.
- `Hexcore.packs.validate_map_scene` now names its third argument
  `asset_root` instead of `shipped_root`.
- `HexcoreArea.register_with_areas()` is a deprecated alias of
  `register_area()`.
- `HexcoreCombatGrid.derive_from_bounds()` is a deprecated alias of
  `derive_grid()`.
- `HexcoreCombatGrid.derive_from_navmesh(samples)` is a deprecated alias of
  `derive_grid_from_navmesh(samples)`.

## Hexcore

Methods:

- `get_dice()`
- `get_rules()`
- `get_content()`
- `get_party()`
- `get_combat()`
- `get_areas()`
- `get_saves()`
- `get_net()`
- `get_packs()`
- `get_assets()`

## Hexcore.dice

Methods:

- `set_seed(seed)`
- `get_seed()`
- `roll(notation)`
- `get_log_size()`
- `clear_log()`

## Hexcore.rules and Hexcore.party

Methods:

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

Signals:

- `quest_started`
- `quest_advanced`
- `quest_completed`
- `rest_started`
- `rest_completed`
- `time_advanced`

## Hexcore.combat, Hexcore.areas, and Hexcore.saves

Methods:

- `registered_areas()`
- `fire_trigger(trigger_id, detail)`
- `open_door(door_id)`
- `close_door(door_id)`
- `request_transition(link_id, target_area)`
- `start_in_place_combat(reason, radius_feet)`
- `derive_grid(min_x, min_z, max_x, max_z)`
- `add_blocked_cells(cells)`
- `add_elevation_cells(cells)`
- `register_sub_area(area)`
- `get_location()`
- `get_active_chunks(chunk_size_feet, radius_chunks)`
- `set_formation(formation)`
- `preview_move(actor_id, x, y)`
- `preview_attack(actor_id, target_id, attack_name)`
- `submit_shove(actor_id, target_id)`
- `submit_throw(actor_id, target_id, item_ref)`
- `preview_throw(actor_id, target_id, item_ref)`
- `submit_jump(actor_id, x, y)`
- `start_sample(data_root, seed)`
- `start_encounter(data_root, encounter_path, seed)`
- `start_campaign(data_root, campaign_path, seed)`
- `continue_game(data_root, save_path, seed)`
- `start_default_combat(data_root, seed)`
- `start_combat_sample(data_root, seed)`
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
- `submit_select_leader(actor_id, player_id)`
- `submit_claim(actor_id, player_id)`
- `advance_exploration(seconds)`
- `advance_time(hours)`
- `submit_attack(actor_id, target_id, attack_name)`
- `submit_cast(actor_id, spell_id, target_id, aim_x, aim_y)`
- `submit_cast_slot(actor_id, spell_id, target_id, aim_x, aim_y, slot_level)`
- `submit_simple(actor_id, action)`
- `submit_intent_dict(intent)`
- `force_door(door_id, method, actor_id)`
- `set_connected_players(players, host_player_id)`
- `submit_reaction(actor_id, accept)`
- `get_cover(attacker_id, target_id)`
- `has_line_of_sight(attacker_id, target_id)`
- `dev_enter_room(room_id)` (development only: load a campaign room at its start entry)
- `run_ai()`
- `get_combat_log()`
- `get_dice_log()`
- `get_gameplay_events()`
- `get_spell_events()`
- `get_linger_zones()`
- `get_surfaces()`
- `create_surface(surface_id, cells, duration_rounds, save_dc)`
- `clear_surface(cells)`
- `resolve_spell_vfx(spell_id)`
- `spell_area_cells(spell_id, origin_x, origin_y, aim_x, aim_y)`
- `resolve_sound(event)`

Signals:

- `started`
- `ended`
- `turn_started`
- `trigger_fired`
- `door_opened`
- `door_closed`
- `dialogue_started`
- `transition_requested`
- `room_changed`
- `action_economy_changed`
- `surface_created`
- `surface_changed`
- `surface_cleared`
- `location_changed`
- `interior_entered`
- `interior_exited`

## Hexcore.packs and Hexcore.content

Methods:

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
- `resolve_model(model_id)`
- `pck_contains_scripts(pck_path)`
- `validate_pck(pck_path)`
- `validate_map_scene(scene_path, pack_root, asset_root)`
- `load_sound_map(data_root)`
- `resolve_sound(event)`
- `pack_handshake_error(client_packs)`

## Hexcore.assets

Methods:

- `resolve(asset_id)`
- `resolve_model(model_id)`
- `resolve_icon(kind, asset_id)`
- `find_missing()`

## Hexcore.net

Methods:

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

### HexcoreArea

Methods:

- `set_area_id(id)`
- `get_area_id()`
- `set_bounds_min(value)`
- `get_bounds_min()`
- `set_bounds_max(value)`
- `get_bounds_max()`
- `register_area()`
- `register_with_areas()`

Properties: `area_id`, `bounds_min`, `bounds_max`.

### HexcoreSpawnPoint

Methods:

- `set_spawn_id(id)`
- `get_spawn_id()`
- `set_party_spawn(value)`
- `get_party_spawn()`

Properties: `spawn_id`, `party_spawn`.

### HexcoreActorSpawn

Methods:

- `set_actor_id(id)`
- `get_actor_id()`
- `set_creature_id(id)`
- `get_creature_id()`
- `set_side(side)`
- `get_side()`

Properties: `actor_id`, `creature_id`, `side`.

### HexcoreEncounterTrigger

Methods:

- `set_trigger_id(id)`
- `get_trigger_id()`
- `set_radius_feet(value)`
- `get_radius_feet()`
- `fire()`

Properties: `trigger_id`, `radius_feet`.

### HexcoreDoor

Methods:

- `set_door_id(id)`
- `get_door_id()`
- `set_open(value)`
- `is_open()`
- `open_door()`
- `close_door()`

Properties: `door_id`, `open`.

### HexcoreAreaLink

Methods:

- `set_link_id(id)`
- `get_link_id()`
- `set_target_area(id)`
- `get_target_area()`
- `set_target_spawn(id)`
- `get_target_spawn()`
- `request_transition()`

Properties: `link_id`, `target_area`, `target_spawn`.

### HexcoreCombatGrid

Methods:

- `set_bounds_min(value)`
- `get_bounds_min()`
- `set_bounds_max(value)`
- `get_bounds_max()`
- `derive_grid()`
- `derive_grid_from_navmesh(samples)`
- `derive_from_bounds()`
- `derive_from_navmesh(samples)`
- `get_width()`
- `get_height()`
- `snap_feet(feet)`

Properties: `bounds_min`, `bounds_max`.
