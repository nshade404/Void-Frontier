# Void Frontier (working title)

A gritty sci-fi tactics game built in Unreal Engine 5.9.

- **System map:** a static hex grid. Each hex has a fixed celestial feature that controls which missions and events appear, and those re-roll every turn.
- **Combat:** FTL-style ship-to-ship combat with room targeting, crew management and charge-based weapons.
- **Captain race:** the race you pick gives ship-specific buffs.

See [docs/DESIGN.md](docs/DESIGN.md) for the design doc.

## Getting started (Unreal Engine 5.9)

**Requirements:** Unreal Engine 5.9 from the Epic Games Launcher, plus a C++ toolchain. On Windows that's Visual Studio 2022 with the *Game development with C++* workload; JetBrains Rider also works.

1. Clone the repo.
2. Right-click `VoidFrontier.uproject` and choose **Generate Visual Studio project files**.
3. Double-click `VoidFrontier.uproject`. When it says modules are missing, click **Yes** to build them. You can also build `VoidFrontierEditor` (Development Editor) from the `.sln`.
4. **First run only:** choose **File → New Level → Empty Level**, then save it as `Content/Maps/SystemMap`. The project's default map points there, and the game mode spawns the whole system map at runtime.
5. Press **Play**.

### System map controls
| Input | Action |
|---|---|
| Left-click | Select or inspect a hex |
| Right-click | Jump to the hex under the cursor |
| Space / Enter | Jump to the selected hex |
| WASD / arrow keys | Pan |
| Mouse wheel | Zoom |
| F | Focus the camera on your ship |
| 1 / 2 / 3 | *(Debug)* Switch to Heavy Thruster / Standard Drive / Jump Drive |

### Tests
Go to **Tools → Session Frontend → Automation**, filter by `VoidFrontier`, then run the hex math tests.

### Code layout
| Folder | Contents |
|---|---|
| `Source/VoidFrontier/Hex` | `FHexCoord` axial hex math, plus `UHexGridLibrary` to use it from Blueprints |
| `Source/VoidFrontier/Map` | `AHexSystemMap` (seeded static layout, fog of war), `AHexTileActor`, `AShipMarker`, celestial features |
| `Source/VoidFrontier/Ship` | Engine types and stats (jump range vs fuel vs dodge) |
| `Source/VoidFrontier/Game` | Game mode (travel rules), game state (turn, fuel, position), camera pawn, player controller, placeholder HUD |
