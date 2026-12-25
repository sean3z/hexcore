# Co-op troubleshooting

Default port: **7777**.

## The client cannot connect

- Confirm the host clicked **Host Co-op** and is still on the lobby or table.
- Use the host LAN address on a home network.
- Forward TCP and UDP **7777** if you play over the internet.
- Allow the game through the host firewall.
- Both players need the same Hexcore version. A version mismatch names both protocol numbers.

## Join is refused

- **No host answered** — nothing answered at that address and port.
- **Pack mismatch** — the client pack id, version, or manifest hash differs from the host.
- A **Modded** pack can join only when the host has the same hash.

## Disconnect and rejoin

If the host drops, clients see **Host disconnected**. A client that reconnects can use the rejoin token saved in `user://hexcore_rejoin.cfg`. The host stays authoritative.

## Lobby

Each player claims a character and readies up. The host validates drafts for claimed lobby characters. NAT traversal and Steam networking are not in this slice.
