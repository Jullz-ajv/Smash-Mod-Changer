# Smash Mod Changer (Switch) — by Jullz

> [Versión en español](README.md)

Homebrew app (.nro) to manage your Super Smash Bros. Ultimate mods (ARCropolis)
directly on the Switch: pick one mod per slot, toggle mods on/off, switch profiles,
check plugins, and swap between Nintendo / Nextendo mode.

## Download the compiled .nro
Grab it straight from the repo: open the **dist/** folder and download
`UltimateModChanger.nro` (every build updates it automatically).
Or go to the **Actions** tab → latest green build → **Artifacts** → **UltimateModChanger**.

Copy it to `sd:/switch/UltimateModChanger/` on your SD card and open it from the homebrew menu.

## How it builds
It compiles by itself on GitHub's servers with devkitPro — you don't need to install anything.
Every push triggers a build; the finished `.nro` lands in `dist/`.

## Controls
- **Menu:** Up/Down + A · L/R switch Switch user · + to quit
- **Lists:** A toggle · B back · Left/Right page jump
- **Character:** A pick a mod for the slot · Y keep the game's original
- **All mods:** X show only active / all (red = slot clash)
- **Plugins:** A remove the flagged files · L Nintendo mode · R Nextendo mode

Nothing is ever deleted: removed files go to `sdmc:/ultimate/_REVISAR_Y_BORRAR`,
and a backup is saved before writing a profile (same ones the PC tool uses).
