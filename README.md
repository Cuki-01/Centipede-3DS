# Centipede 3DS

A modern arcade remake of the 1981 classic **Centipede**, built from scratch in C++ for the **Nintendo 3DS** family using `libctru` and `citro2d` — featuring classic arcade action enhanced with stereoscopic 3D depth, power-ups, combo multipliers, and bonus stages.

## Features

- **Classic Arcade Gameplay**: Authentic Centipede splitting, Spider, Flea (Wave 2+), Scorpion (Wave 4+) with poisoned mushrooms, Twin/Triple waves, and Frenzy rounds.
- **20-Second Bonus Stages**: Every 4th wave (`Wave 4, 8, 12...`) triggers a risk-free **Bonus Stage** with a free Double Laser, waves of Fleas, Spiders, and fast Centipede heads, plus end-of-round bonus points before restoring the arena.
- **Stereoscopic 3D Diorama**: Multi-layered depth separation on the top screen with parallax starfields, grounded mushrooms, elevated enemies, and pop-out laser/explosion effects.
- **Custom 8x8 Pixel-Art Font**: Crisp, arcade-accurate bitmap typography with zero bilinear blur.
- **Power-Ups & Combo System**: Collect **Double Laser** and **Blue Shield** drops from destroyed mushrooms and chain enemy hits up to a **4x** score multiplier.
- **Interactive Bottom Screen UI**:
  - **GAME Tab**: Live score, high score, 1UP progress bar, active power-up indicators, and relative touch-trackball movement.
  - **STATS Tab**: Persistent SD card tracking (`sdmc:/centipede_save.dat`) for games played, best wave, enemies defeated, mushrooms destroyed, and power-ups collected (with safe two-step reset).
  - **INFO Tab**: Illustrated enemy & power-up encyclopedia with animated sprites and point values.
- **Synthesized Chiptune Audio**: Custom procedural sound effects and dual-tempo background music via `ndsp`, with instant switching between **All Audio**, **SFX Only**, and **Muted**.

## Controls

| Input | Action |
| :--- | :--- |
| **Circle Pad / D-Pad** | Move Bug Blaster (shooter) |
| **Touch Screen (Drag)** | Trackball-style shooter movement |
| **A / B / R** | Fire (hold for autofire) |
| **L** | Switch bottom-screen tabs (`GAME` / `STATS` / `INFO`) |
| **START / X** | Pause / Resume game |
| **SELECT** | Exit to Homebrew Launcher (in `.3dsx` mode) |

## Installation

1. Download the latest release (`centipede-3ds.3dsx` or `centipede-3ds.cia`) from the **Releases** page or via **Universal-Updater**.
2. **For `.3dsx`**: Copy `centipede-3ds.3dsx` to `sdmc:/3ds/` and launch it from the Homebrew Launcher.
3. **For `.cia`**: Copy `centipede-3ds.cia` to your SD card and install it using **FBI**.

## Building from Source

Requires **devkitARM**, **libctru**, and **citro2d** (plus `bannertool`, `makerom`, and `3dstool` to package the `.cia`):

```bash
# Build .3dsx
make

# Build installable .cia with icon and audio banner
make cia
```

## Credits

- **Developer**: Cuki
- **Libraries**: devkitPro (`libctru`, `citro2d`, `citro3d`)