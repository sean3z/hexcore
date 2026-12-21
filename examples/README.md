# Examples

The playable Godot combat sample lives in `sample/`. This folder keeps the
campaign rules example and three runtime packs: `briarwatch_manor/`,
`goblin_den/`, and `mothwick_vale/`. See [docs/your-first-campaign.md](../docs/your-first-campaign.md)
to build Goblin Den from YAML, and [docs/demo-campaign.md](../docs/demo-campaign.md)
for the Mothwick Vale demo.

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
