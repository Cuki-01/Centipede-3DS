# Centipede 3DS

A modern arcade reimagining of the 1981 classic **Centipede** for the **Nintendo 3DS** family, written in C++ with `libctru` and `citro2d`. Combines classic arcade action with stereoscopic 3D depth, power-ups, combo multipliers, bonus stages, armored boss waves, unlockable arcade medals, and a global Top 10 leaderboard.

## Features

- **Classic Arcade Action & Wave Progression**: Authentic centipede splitting, spiders, fleas (Wave 2+), scorpions (Wave 4+) with poisoned mushrooms, twin/triple waves, frenzy rounds, and **Triple Hyper Frenzy** (Waves 9 & 10).
- **Chroma Boss Battles (Wave 11+)**: Every 11th wave (`Wave 11, 22, 33...`) unleashes a 14-segment armored multicolor centipede boss (`44 HP`) with a yellow head, translucent Boss Health Bar, hit-flash feedback, and a `+5,000 pts` + `1UP` defeat bonus.
- **20-Second Bonus Stages**: Every 4th wave (`Wave 4, 8, 12...`) launches a risk-free bonus round with a free Double Laser, waves of fleas, spiders, and fast centipede heads, plus end-of-round bonus points.
- **10 Unlockable Arcade Medals**: Earn persistent achievements in real time with a translucent slide-down trophy banner and chiptune jingle, and browse your medal showcase inside the `STATS` tab.
- **Stereoscopic 3D Diorama**: Multi-layered depth separation on the top screen with parallax starfields, grounded mushrooms, elevated enemies, and pop-out laser/explosion effects.
- **Global Top 10 Online Leaderboard**: Submit scores over HTTPS (`libcurl` + `mbedtls`) with custom arcade nicknames (`Swkbd`), HMAC-SHA256 payload signing, and server-side score/name validation.
- **Custom 8x8 Pixel-Art Font**: Crisp bitmap typography with zero bilinear blur.
- **Power-Ups & Combo System**: Collect **Double Laser** and **Blue Shield** drops from destroyed mushrooms and chain enemy hits up to a **4x** score multiplier.
- **Interactive Bottom Screen UI**:
  - **GAME Tab**: Live score, high score, 1UP progress bar, active power-up indicators, and touch-trackball movement.
  - **STATS Tab**: Non-blocking async SD card tracking (`sdmc:/centipede_save.dat`) for games played, best wave, enemies defeated, mushrooms destroyed, power-ups collected, and the **Medals (`A`)** showcase (with safe two-step stats reset that preserves unlocked medals).
  - **INFO Tab**: Illustrated enemy & power-up guide with animated sprites and point values.
  - **RANK Tab**: Live Top 10 online leaderboard with nickname editing (`Y`), instant refresh (`X`), and best-score submission (`A`).
- **3-Track Synthesized Chiptune Audio**: Procedural sound effects and 128-step arcade music tracks (`Standard`, `Triple Wave`, and `Frenzy / Bonus`) via `ndsp` that pause and resume seamlessly across waves, with instant switching between **All Audio**, **SFX Only**, and **Muted**.

## Scoring & Bonus Rules

- **Mushroom (Destroyed)**: `1 pt` — drops **Double Laser** or **Blue Shield** power-ups
- **Centipede Segment**: `10 pts` (`30 pts` in Frenzy) — head shots award `100 pts` (`300 pts` in Frenzy); splitting creates new heads
- **Flea**: `200 pts` — spawns from Wave 2+ when lower-arena mushrooms are sparse
- **Spider**: `300 – 900 pts` — higher points when destroyed at close range
- **Scorpion**: `1,000 pts` — spawns from Wave 4+ and poisons mushrooms it touches
- **Chroma Boss (Wave 11+)**: `25 pts / armor hit` + `+5,000 pts` & `1UP` defeat bonus
- **Combo Multiplier**: `x1` → `x4` — consecutive enemy hits without missing increase the multiplier
- **Bonus Stage Clear**: `150 pts / kill` — `+1,000 pts` perfection bonus for `15+` kills in 20 seconds
- **Extra Life (1UP)**: Every `12,000 pts` (and upon defeating a Chroma Boss) — up to a maximum of `6` lives

> **Privacy Note:** Online leaderboard submissions only send your chosen nickname, score, wave, and a randomly generated local ID stored in `sdmc:/centipede_save.dat` — no personal or console-identifying data is ever collected.

## Controls

- **Circle Pad / D-Pad**: Move Bug Blaster (shooter)
- **Touch Screen (Drag)**: Trackball-style shooter movement
- **A / B / R**: Fire (hold for autofire)
- **L** (or **L / R** while paused): Switch bottom-screen tabs (`GAME` / `STATS` / `INFO` / `RANK`)
- **START / X**: Pause / Resume game
- **A / Left / Right / B** *(in `STATS` tab)*: Open **Medals (`A`)**, browse medal pages (`Left` / `Right`), return (`B`)
- **Y / X / A** *(in `RANK` tab)*: Edit player name (`Y`), Refresh Top 10 (`X`), Submit best score (`A`)
- **SELECT**: Exit to Homebrew Launcher (in `.3dsx` mode)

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
   make
   make cia
   ```

## Credits

- **Developer**: Cuki
- **Libraries**: devkitPro (`libctru`, `citro2d`, `citro3d`, `libcurl`, `mbedtls`)