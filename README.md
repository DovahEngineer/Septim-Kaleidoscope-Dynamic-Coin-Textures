# Septim Kaleidoscope

**A magical spectrum of Septims for Skyrim.**

Septim Kaleidoscope replaces the appearance of Skyrim's Septim coins
with seven colorful textures and supports automatic kaleidoscopic color
cycling during gameplay.

## Features

Seven coin colors are included:

-   Red
-   Green
-   Blue
-   White
-   Black
-   Pink
-   Orange

The mod uses runtime texture replacement through LuaLoader.

## Requirements

-   Skyrim Special Edition (supported runtime version)
-   SKSE64
-   LuaLoader and its required runtime dependencies

Install and configure the required dependencies before launching the
game.

## Installation

1.  Install **Septim Kaleidoscope** through Mod Organizer 2 (MO2).
2.  Rename the installed MO2 mod folder to **`KAL`**. The Lua
    configuration below expects this exact folder name.
3.  Make sure all seven `.dds` files are directly inside the mod's
    `Textures` folder.
4.  Ensure the mod is enabled in MO2.
5.  Install and enable SKSE64 and LuaLoader.
6.  Launch Skyrim through MO2.

### Expected MO2 mod folder

``` text
KAL/
├── Textures/
│   ├── coin01_red.dds
│   ├── coin01_green.dds
│   ├── coin01_blue.dds
│   ├── coin01_white.dds
│   ├── coin01_black.dds
│   ├── coin01_pink.dds
│   └── coin01_orange.dds
└── [Lua script location, as configured for your LuaLoader setup]
```

MO2 exposes the files in `KAL/Textures` to the game as:

``` text
Data/Textures/coin01_red.dds
Data/Textures/coin01_green.dds
Data/Textures/coin01_blue.dds
Data/Textures/coin01_white.dds
Data/Textures/coin01_black.dds
Data/Textures/coin01_pink.dds
Data/Textures/coin01_orange.dds
```

## Required configuration: `main.lua`

**You must configure the texture directory in `main.lua` before using
the mod.**

Find the `textureDirectory` setting and replace the placeholders with
the correct values for your Windows and MO2 installation:

``` lua
local textureDirectory =
    "C:\\Users\\{username}\\AppData\\Local\\ModOrganizer\\{Skyrim MO2 directory}\\mods\\KAL\\Textures"
```

Replace:

-   `{username}` with your Windows account username.
-   `{Skyrim MO2 directory}` with the directory containing your Skyrim
    MO2 instance.

For example:

``` lua
local textureDirectory =
    "C:\\Users\\Alex\\AppData\\Local\\ModOrganizer\\Skyrim Special Edition MODS\\mods\\KAL\\Textures"
```

Keep the double backslashes (`\\`) in the Lua string. Confirm that the
resulting directory exists and contains all seven DDS files.

**Important:** If you rename the MO2 mod folder from `KAL`, update the
path in `main.lua` to match.

## Troubleshooting

### Textures are not found

-   Check that the MO2 mod is enabled.
-   Confirm that the installed mod folder is named `KAL`, or update the
    Lua path to match its actual name.
-   Check that all seven DDS files are inside the `Textures` folder.
-   Verify the full `textureDirectory` path in `main.lua`.
-   Launch Skyrim through MO2 so its virtual file system is active.

### Septims do not change appearance

-   Confirm that SKSE64 and LuaLoader are installed and loading
    correctly.
-   Check the LuaLoader log for errors.
-   Confirm that the Lua script is being loaded and its `SaveLoaded`
    event is running.

## Compatibility

Mods that alter Septim meshes, shader materials, or coin textures may
conflict with this mod. Compatibility with every such mod has not been
tested.

## Credits

Created by the mod author.

When reporting an issue, include your LuaLoader log and details of your
MO2 installation.
