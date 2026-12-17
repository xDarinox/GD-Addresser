# GD Addresser

![GD Addresser Preview](https://raw.githubusercontent.com/xDarinox/GD-Addresser/refs/heads/main/images/preview.png)

An in-game memory address and offset lookup utility for **Geometry Dash** built with Geode.

## Features
- **Fast Class & Entry Search:** Quickly filter Geometry Dash classes, member variables, and functions right inside the game.
- **Real-Time Address Calculation:** Automatically resolves relative offsets against the current `GeometryDash.exe` base address (`base + offset`).
- **One-Click Copy:** Copy exact runtime memory addresses or offsets straight to your clipboard for debugging and reverse engineering.

## Usage
1. Open the **GD Addresser** popup from the `MenuLayer` or via keybind `F10`.
2. Select a class from the left list (use the search bar to filter by name).
3. Switch between **Members** and **Functions**, filter entries, and click **COPY** next to any item to copy its address.

## Credits
- [Geode SDK](https://github.com/geode-sdk) for loader
- [RobTop](https://www.youtube.com/@RobTopGames) for game