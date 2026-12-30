# Centipede 3DS

A modern arcade remake of the 1981 classic **Centipede**, built from scratch in C++ for the **Nintendo 3DS** family using `libctru` and `citro2d` — featuring classic arcade action enhanced with stereoscopic 3D depth, power-ups, combo multipliers, bonus stages, and a global online leaderboard.

## Features

- **Classic Arcade Gameplay**: Authentic Centipede splitting, Spider, Flea (Wave 2+), Scorpion (Wave 4+) with poisoned mushrooms, Twin/Triple waves, and Frenzy rounds.
- **20-Second Bonus Stages**: Every 4th wave (`Wave 4, 8, 12...`) triggers a risk-free **Bonus Stage** with a free Double Laser, waves of Fleas, Spiders, and fast Centipede heads, plus end-of-round bonus points before restoring the arena.
- **Stereoscopic 3D Diorama**: Multi-layered depth separation on the top screen with parallax starfields, grounded mushrooms, elevated enemies, and pop-out laser/explosion effects.
- **Online Global Top 10 Leaderboard**: Compete worldwide directly from your 3DS via HTTPS (`libcurl` + `mbedtls`), complete with custom arcade nicknames (`Swkbd`), automatic high-score submission, HMAC-SHA256 payload signing, and server-side anti-cheat/profanity filtering.
- **Custom 8x8 Pixel-Art Font**: Crisp, arcade-accurate bitmap typography with zero bilinear blur.
- **Power-Ups & Combo System**: Collect **Double Laser** and **Blue Shield** drops from destroyed mushrooms and chain enemy hits up to a **4x** score multiplier.
- **Interactive Bottom Screen UI**:
  - **GAME Tab**: Live score, high score, 1UP progress bar, active power-up indicators, and relative touch-trackball movement.
  - **STATS Tab**: Persistent SD card tracking (`sdmc:/centipede_save.dat`) for games played, best wave, enemies defeated, mushrooms destroyed, and power-ups collected (with safe two-step reset).
  - **INFO Tab**: Illustrated enemy & power-up encyclopedia with animated sprites and point values.
  - **RANK Tab**: Live Top 10 online leaderboard with custom player name editing (`Y`), instant refresh (`X`), and best-score submission (`A`).
- **Synthesized Chiptune Audio**: Custom procedural sound effects and dual-tempo background music via `ndsp`, with instant switching between **All Audio**, **SFX Only**, and **Muted**.

## Scoring & Bonus Rules

| Target / Event | Points | Notes |
| :--- | :--- | :--- |
| **Mushroom (Destroyed)** | `1 pt` | Drops **Double Laser** or **Blue Shield** power-ups |
| **Centipede Segment** | `10 pts` | Head shots award bonus points; splitting creates new heads |
| **Flea** | `200 pts` | Spawns from Wave 2+ when lower-arena mushrooms are sparse |
| **Spider** | `300 – 900 pts` | Higher points when destroyed at close range |
| **Scorpion** | `1,000 pts` | Spawns from Wave 4+ and poisons mushrooms it touches |
| **Combo Multiplier** | `x1` → `x4` | Consecutive enemy hits without missing increase the multiplier |
| **Bonus Stage Clear** | `150 pts / kill` | `+1,000 pts` perfection bonus for `15+` kills in 20 seconds |
| **Extra Life (1UP)** | Every `12,000 pts` | Up to a maximum of `6` lives |

> **Privacy Note:** Online leaderboard submissions only send your chosen nickname, score, wave, and a randomly generated local ID stored in `sdmc:/centipede_save.dat` — no personal or console-identifying data is ever collected.

## Controls

| Input | Action |
| :--- | :--- |
| **Circle Pad / D-Pad** | Move Bug Blaster (shooter) |
| **Touch Screen (Drag)** | Trackball-style shooter movement |
| **A / B / R** | Fire (hold for autofire) |
| **L** (or **L / R** while paused) | Switch bottom-screen tabs (`GAME` / `STATS` / `INFO` / `RANK`) |
| **START / X** | Pause / Resume game |
| **Y / X / A** *(in `RANK` tab)* | Edit player name (`Y`), Refresh Top 10 (`X`), Submit best score (`A`) |
| **SELECT** | Exit to Homebrew Launcher (in `.3dsx` mode) |

## Installation

1. Download the latest release (`centipede-3ds.3dsx` or `centipede-3ds.cia`) from the **Releases** page or via **Universal-Updater**.
2. **For `.3dsx`**: Copy `centipede-3ds.3dsx` to `sdmc:/3ds/` and launch it from the Homebrew Launcher.
3. **For `.cia`**: Copy `centipede-3ds.cia` to your SD card and install it using **FBI**.

## Building from Source

Requires **devkitARM**, **libctru**, **citro2d**, **3ds-curl**, and **3ds-mbedtls** (plus `bannertool`, `makerom`, and `3dstool` to package the `.cia`):

1. Copy the template leaderboard configuration file and set your endpoint URL and HMAC secret:
   ```bash
   cp include/SecretKey.hpp.example include/SecretKey.hpp
   ```
2. Compile the `.3dsx` or `.cia` package:
   ```bash
   # Build .3dsx
   make

   # Build installable .cia with icon and audio banner
   make cia
   ```

## Credits

- **Developer**: Cuki
- **Libraries**: devkitPro (`libctru`, `citro2d`, `citro3d`, `libcurl`, `mbedtls`)