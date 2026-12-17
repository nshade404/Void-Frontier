# Void Frontier: Design Doc (v0.1)

> Status: draft for step 1. Values are placeholders to be tuned in play-testing. Items marked **[OPEN]** need a decision.

## 1. Pitch
You are the captain of a worn-down ship with a full crew, scraping a living on a lawless frontier. You choose where to fly on a static hex map of the star system. Each hex's celestial body decides what work is available. Pirates, rivals and the main story push back, and fights play out as real-time-with-pause ship-to-ship battles in the style of FTL.

**Tone:** gritty and industrial. Ships are cramped and patched together, crews are tired, resources are scarce, and every jump costs something.

## 2. Core loop
1. **Plan:** look at the system map and choose a hex to travel to (spends fuel and 1 turn).
2. **Arrive:** an event may trigger on arrival (pirate ambush, distress call, story beat).
3. **Work:** take one of the missions currently offered in that hex.
4. **Resolve:** the mission may end in combat, and you earn rewards (credits, resources, crew, parts).
5. **Upkeep:** pay crew and repair the ship, and the world advances one turn (missions and threats re-roll).

## 3. System map (hex grid)
- **Static layout:** the hex grid and each hex's celestial feature are authored or seeded once and **never change** during a campaign.
- **Dynamic contents:** each turn, every hex re-rolls its **mission board**, **threat level** and **events** using weighted tables keyed to its feature.
- **Travel:** click a hex to see its info panel, then confirm to travel. One jump takes 1 turn. The installed **engine** sets the jump range (in hexes) and the fuel cost per jump, and it also affects combat stats (see 3.3).
- **Fog of war:** unexplored hexes are hidden. A hex is **revealed permanently** once it's in sensor range or visited, which shows its celestial feature. Its missions and threats show as **???** until the hex is **scanned** (by visiting it or using a scan action).

### 3.1 Celestial features → missions
| Feature | Mission types | Typical rewards | Hazards |
|---|---|---|---|
| Asteroid Belt | Mining, salvage sweeps, smuggler hunts | Ore, scrap | Micro-impacts (hull damage), pirates hiding in the rocks |
| Gas Giant | Gas harvesting (special scoop required), fuel runs | Fuel, rare gases | Storms (shields down), crushing depth |
| Rocky Planet / Moon | Surface survey, colony supply, rescue | Credits, crew recruits | Hostile settlers |
| Ice Field | Water/ice hauling, wreck recovery | Water (life support), salvage | Low visibility (sensors weakened) |
| Nebula | Data scans, ambush escort, smuggling | Data, contraband | Ion interference (weapons charge slower) |
| Derelict / Station Ruins | Boarding salvage, data recovery | Rare parts, story clues | Boarders, failing reactors |
| Trade Station | Trade, repairs, recruit crew, contracts | Services | Low risk; bounties may be posted |
| Star Corona / Binary Star | Solar collection, research | Energy cells, research | Heat damage each turn |

Each feature also sets the **combat backdrop** and can add a **battle modifier** (for example, a nebula slows weapon charging for both ships).

### 3.2 Turn re-roll rules
- Each hex holds 0-3 missions drawn from its feature's weighted table.
- A mission expires after N turns (default 2-4), so the board feels alive.
- **Threat level** (0-5) drifts each turn and goes up next to pirate-held hexes. It sets the chance of an ambush on arrival and the strength of enemies.
- Story missions are fixed to specific hexes and don't re-roll.
- Scanned info is only good for the current turn. When the board re-rolls, a hex's missions go back to **???** unless you are in it or it's in sensor scan range.

### 3.3 Engines (travel ↔ combat trade-off)
Engines are a design trade-off, not a straight upgrade. Placeholder values:

| Engine | Jump range | Fuel per jump | Combat dodge | Other combat effects |
|---|---|---|---|---|
| Heavy Thruster (slow) | 1 hex | 1 | High (+15%) | Slow FTL flee charge |
| Standard Drive | 2 hexes | 2 | Medium (+5%) | Normal flee charge |
| Jump Drive (fast) | 3 hexes | 3 | Low (+0%) | Fast flee charge |

Manning the Engines station and powering it more raise dodge on top of these base values.

## 4. Captain and crew
- **Captain race** (chosen at the start) gives **ship-wide** buffs, such as faster automatic repairs or faster weapon charging. Placeholder races:

| Race | Flavor | Ship buff | Drawback |
|---|---|---|---|
| Human (Belter) | Tough frontier miners | +25% mining yield, hull repair is cheaper | No special bonuses in combat |
| Vossk | Militaristic reptilians | Weapons charge 10% faster | Crew wages +15% |
| Ixari | Gas-born symbionts | Gas harvesting without the special scoop, +1 fuel efficiency | Lower hull HP |
| Synth | Ex-industrial AIs | Systems repair 25% faster, no oxygen penalty for the captain | Crew morale −1 |

- **Crew:** each crew member has a race, skills (Piloting, Engines, Weapons, Shields, Repair, Combat) that improve with use, HP and morale.
- **Crew race bonuses apply only to the station that crew member is manning**, never to the whole ship. Placeholder examples:

| Crew race | Station bonus while manning |
|---|---|
| Voltari (electric beings) | +2 free power to the system they man |
| Vossk | Weapons in the manned room charge 15% faster |
| Ixari | +10% dodge when manning Piloting or Engines |
| Synth | Manned system repairs itself slowly; doesn't need oxygen |
| Human (Belter) | Repairs in the manned room are 25% faster |
- Crew can be hired at stations, rescued on missions, or lost permanently in combat.

## 5. Ship-to-ship combat (FTL-style)
**Layout:** your ship sits on the left and the enemy's on the right. The backdrop is the current hex's celestial feature. Combat runs in real time and **can be paused at any time** to give orders.

### 5.1 Ships and rooms
- Each ship is a grid of **rooms** joined by doors. Some rooms hold a **system**:
  - **Piloting** (needs crew, or the ship can't dodge or flee)
  - **Engines** (dodge chance and flee charge)
  - **Shields** (a layer that blocks one hit, then recharges)
  - **Weapons** (powers weapon mounts)
  - **Oxygen**, **Medbay**, **Sensors**, **Doors**
- **Reactor power:** a limited number of power bars shared between systems.
- **System damage:** each damaged bar takes power away until it's repaired.

### 5.2 Crew in combat
- Select crew and right-click a room to move them there. They path through doors.
- **Manning a station** (Piloting, Engines, Shields, Weapons) gives a bonus that grows with the matching skill.
- **Repair:** crew in a damaged room fix it over time, and Repair skill speeds this up.
- Also handle fires, hull breaches (oxygen loss) and enemy boarders.

### 5.3 Weapons
- Each weapon has a **charge time** and **fires only when fully charged**.
- Targeting UI: select a weapon, then click an **enemy room** to target it. It fires automatically on full charge, or on manual fire if auto-fire is off.
- Weapon types: Laser (multiple shots, blocked by shields), Missile (ignores shields, uses ammo), Ion (drains shields and systems), Beam (sweeps across rooms, needs shields down).
- Hits damage hull HP plus the targeted room's system, and can start fires, breaches or crew injuries.

### 5.4 Ending a fight
- **Win:** enemy hull reaches 0 (salvage), or their crew is all dead (bigger salvage, ship can be captured **[OPEN]**).
- **Flee:** charge the FTL drive (needs Piloting and Engines working).
- **Lose:** your hull reaches 0, which is **permadeath**: the run ends and you start a new campaign (roguelike). Saving is only for suspending a run, not reloading it.

## 6. Resources
Credits, Fuel, Ore, Gas, Scrap (repairs), Missiles, Data. Fuel is the core pressure that pushes you to keep working.

## 7. Main story (placeholder)
Story hexes unlock as the campaign goes on. Details come in a later step.

## 8. Technical plan (Unreal Engine 5.9, C++ core + Blueprints)
| Module | Key classes | Notes |
|---|---|---|
| Hex map | `FHexCoord` (axial q,r), `UHexGridSubsystem`, `AHexTileActor` | Axial coordinates, neighbor and distance math, click selection |
| Data | `UCelestialFeatureData` (DataAsset), `UMissionTable` (DataTable) | Designers tune the tables without touching code |
| Turns | `UTurnManagerSubsystem` | Runs the per-hex re-roll, threat drift and mission expiry |
| Campaign | `UCampaignSaveGame`, `UCaptainRaceData`, `UCrewRaceData`, `UEngineData` | Seed, turn, ship and crew state, revealed and scanned hexes. A single save slot per run (permadeath) |
| Combat | `AShipPawn`, `URoomComponent`, `UShipSystemComponent`, `ACrewCharacter`, `UWeaponComponent` | Real-time-with-pause on a 2D/2.5D side view |
| UI | UMG widgets: hex info panel, mission board, combat HUD and targeting | |

## 9. Build steps
1. **Design doc** (this doc) ✅
2. Unreal project skeleton plus the hex system map (generate, render, click-to-travel)
3. Turn system: mission and threat re-rolls, mission board UI
4. Combat prototype: two ships, rooms, crew movement, weapon charging and targeting
5. Captain races, crew skills and resources wired into the game
6. Main story hooks, polish and art
