# Summon Object

A Skyrim Special Edition SKSE plugin and Lua mod that adds custom Dragon Shouts for summoning random food, weapons, and world objects directly at your crosshair.

## Overview

With **Summon Object**, custom Dragon Shouts are dynamically registered at runtime without polluting or bloating your `.ess` save files. Simply equip one of the shouts in your Magic menu, aim where you want the item to appear, and shout to summon a random object from your configured pools.

## Included Shouts

- **Summon Random Food:** Conjures a random food or drink item (such as Sweet Rolls, Cheese Wheels, Apple Pie, or Nord Mead) at your crosshair.
- **Summon Random Weapon:** Conjures a random weapon (ranging from Iron Swords to Daedric gear and unique artifacts like Dawnbreaker or Chillrend) at your crosshair.
- **Summon Mystery Item:** Conjures a surprise pick from the combined food and weapon pools at your crosshair.

## Requirements

- **Skyrim Special Edition** (1.6+ / Anniversary Edition or compatible runtime)
- **SKSE64** matching your Skyrim runtime version
- **Address Library for SKSE Plugins**

## Installation

1. Install **SKSE64** and **Address Library for SKSE Plugins**.
2. Install this mod using your preferred mod manager (Mod Organizer 2 or Vortex), or extract the archive directly into your Skyrim `Data/` directory.
3. Launch Skyrim through the SKSE loader (`skse64_loader.exe`).

## How to Use

1. Load an existing save or start a new game—the custom shouts are unlocked automatically.
2. Open the **Magic -> Shouts** menu and equip **Summon Random Food**, **Summon Random Weapon**, or **Summon Mystery Item**.
3. Aim at the ground, table, or area where you want the object to appear.
4. Use the shout to spawn a random item at your crosshair.

## Customization (`main.lua`)

You can customize the item pools, add new Form IDs, or create brand-new shouts by editing `main.lua` in any text editor:

```lua
local FOODS = {
    { id = 0x00064B3D, name = "Sweet Roll" },
    { id = 0x00064B33, name = "Goat Cheese Wheel" },
    { id = 0x00064B34, name = "Eidar Cheese Wheel" }
}

Player.RegisterCustomShout(
    "Summon Random Food",
    "Summons a random food or drink item at your crosshair.",
    function()
        local pick = FOODS[math.random(#FOODS)]
        Player.PlaceObjectAtCrosshair(pick.id)
    end
)
```

### Popular Base-Game Form IDs

| Form ID | Object |
| :--- | :--- |
| `0x00064B3D` | Sweet Roll |
| `0x00064B33` | Goat Cheese Wheel |
| `0x00064B34` | Eidar Cheese Wheel |
| `0x000139B9` | Daedric Sword |
| `0x0004E4EE` | Dawnbreaker |
| `0x000F3923` | Treasure Chest (Empty) |

> **Tip:** You can find any item or object's Form ID in-game by opening the console (`~`) and typing `help "object name" 0`.

## Building from Source

- Built with **C++23**, **Xmake**, and **CommonLibSSE-NG** + **sol2**.
- Ensure `SKSE` / `CommonLibSSE-NG` dependencies are configured in `xmake.lua` before building.

## License

Copyright (c) 2026 Dovah Engineer. All Rights Reserved.

1. Permissions
You are permitted to:
  a. Download and use this software for personal, non-commercial use from the official distribution channel(s) authorized by the copyright holder.
  b. View the source code on the official public repository for learning, inspection, or debugging purposes.
  c. Fork the official repository and submit Pull Requests or issue reports solely for the purpose of contributing improvements back to the official project.

2. Restrictions
Without explicit prior written permission from the copyright holder, you may NOT:
  a. Redistribute, re-upload, mirror, or publish this software, its source code, or compiled binaries on any website, mod hub, package registry, or other channel.
  b. Distribute modified versions, derivative works, or bundled packs containing this software.
  c. Sell, rent, sublicense, or otherwise commercially exploit this software or any part of it.

3. Contributions
By submitting a Pull Request, patch, or other contribution to the official repository, you agree that the copyright holder is granted a perpetual, worldwide, royalty-free, irrevocable license to use, modify, integrate, and distribute your contribution as part of this project under this license.

4. Disclaimer
THIS SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE, AND NONINFRINGEMENT. IN NO EVENT SHALL THE COPYRIGHT HOLDER BE LIABLE FOR ANY CLAIM, DAMAGES, OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT, OR OTHERWISE, ARISING FROM, OUT OF, OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.