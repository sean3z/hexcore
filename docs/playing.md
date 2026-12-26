# Playing Hexcore

## Download and run

1. Download the player zip for your platform:
   - `hexcore-player-linux-x86_64-0.1.3.zip`
   - `hexcore-player-windows-x86_64-0.1.3.zip`
2. Unzip it.
3. Run the game:
   - Linux: `./Hexcore.x86_64`
   - Windows: `Hexcore.exe`

The title screen lists campaigns found in `campaigns/` next to the game.
Briarwatch Manor is included as the example campaign. A progress screen
appears while the game starts and while a chosen campaign loads.

## Co-op

Default port: **7777**.

### Host

1. Choose a campaign.
2. Click **Host Co-op**.
3. Tell the other player your IP address and port.

On a home network the other player can often join with your LAN address.
To play over the internet, forward TCP and UDP **7777** on the host router
to the host computer. Allow the game through the host firewall:

- Linux: `sudo ufw allow 7777` if you use ufw
- Windows: allow `Hexcore.exe` on private networks when the firewall prompt appears

### Join

1. Enter the host address and port on the title screen.
2. Click **Join**.

If the client cannot connect, the game shows a player-facing error:

- **No host answered** — nothing answered at that address and port
- **Version mismatch** — the message names this game's version and both protocol numbers

Both players need the same Hexcore version.

See [controls-and-settings.md](controls-and-settings.md) for keys and the settings screen, and [coop-troubleshooting.md](coop-troubleshooting.md) if a join fails.
