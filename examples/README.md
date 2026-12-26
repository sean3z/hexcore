# Examples

The playable Godot combat sample lives in `sample/`. This folder keeps the
campaign `rules.yaml` file and notes.

Mothwick Vale is staged in `campaign/mothwick_vale`. Briarwatch Manor and
Goblin Den are test fixtures in `tests/fixtures/`.

`rules.yaml` is a per-campaign optional-rules file using only 2014 optional
rules. Homebrew is out of scope for v1.

Co-op keys:

- `max_players` — listen-server slot count, 1 to 6. The current slice is
  tested with 2.
- `shared_party_vision` — default `false`. Each player sees only what their
  claimed characters can see. AI companions contribute vision to the player
  they follow. Set `true` for shared party vision.
- `reaction_timeout_ms` — owning player reaction prompt timeout; default
  skip.
- `disconnect_policy` — `ai` hands dropped characters to AI; `pause` freezes
  the session until that slot rejoins.
