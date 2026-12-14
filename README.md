# FPS
My FPS shooting game!

An Unreal Engine 5.8 first-person shooter built on Epic's First Person template, with **Kestrel**,
an extraction-shooter mode: loot containers, a gear and inventory grid, AI squads that loot and fight,
extraction zones, and a home base with a stash and a shop.

## What's in this repo

| Folder | What it is |
|---|---|
| `Source/FPS/Kestrel/` | The extraction-shooter systems: loot tables, inventory, containers, extraction, bot looting, save game, HUDs |
| `Source/FPS/Variant_Shooter/` | The shooter template, extended with Kestrel guns, armour and looting |
| `Source/FPS/Variant_Horror/` | The template's horror variant (unchanged) |
| `Config/` | Project settings (engine, input, game) |
| `FPS.uproject` | The project file |

The `Content/` folder (maps, meshes, materials, about 12 GB) is **not** in this repo: it is too large for
normal GitHub. To share it, use [Git LFS](https://git-lfs.com) or keep it backed up separately.

## Opening the project

1. Install Unreal Engine 5.8 from the Epic Games Launcher.
2. Copy your `Content/` folder next to `FPS.uproject`.
3. Double-click `FPS.uproject` and let Unreal build the C++ code (on a Mac this needs Xcode).

## Controls (Kestrel)

F interact / take all · G pick up to rig · Tab or I backpack · M map · Z or middle mouse to mark a spot
