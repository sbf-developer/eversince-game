# Eversince

A native Unreal Engine 5.5 C++ prototype of [Evermere](https://github.com/sbf-developer/game/tree/cfcc60367676511b1dcd4f56588fe44e845b4b4a). Start on the coast west of Alder Crown, visit the market and inn, or glide north towards the mountains. This is a source project. No packaged game, production character rigs or motion capture are included.

**Verification status:** The standalone terrain, strategy and asset tests ran successfully. Unreal Engine was unavailable when this version was authored. The editor build, material import, rendering, collision and input still require verification in UE 5.5.

## Windows

Install Unreal Engine 5.5 and Visual Studio 2022 with Game development with C++ and the Windows SDK. Extract the entire project. From PowerShell in this folder run

```powershell
.\Build.ps1 -Play
```

For a custom engine location run

```powershell
.\Build.ps1 -Engine 'D:\Epic\UE_5.5' -Play
```

The script builds the editor target, imports the source atlases and constructs five materials under Content/Art using Unreal's Python commandlet. It launches a standalone game window with the editor executable. Run the script before opening the project manually. In the editor use Play. The blank Entry map is intentional. The game mode generates the world at runtime. The script skips existing materials to preserve edits.

The default renderer targets a desktop GPU with Lumen and virtual shadow maps. This configuration has not been benchmarked on an integrated GPU. The [browser version](https://github.com/sbf-developer/game) is still available for lightweight play.

## Controls

| Input | Action |
| --- | --- |
| WASD, mouse, left Shift | Move, look, sprint |
| Space | Jump |
| G | Open or fold the glider |
| Space / C | Rise or descend while gliding or swimming |
| V | Cycle first person, shoulder and chase views |
| E | Talk, operate the inn door, or hold facing a tree and climb with W/S |
| 1, left click | Equip or stow hatchet, cut a nearby tree |
| 0 / 2 / 3 / 4 | Fists / sword / bow / Crown rifle |
| Left click / R | Perform selected action / reload Crown charges |
| Hold right mouse | Pull toward solid scenery under the reticle. Release to coast, Space to vault or G to glide |
| B | Buy bread near the baker |

Walk northeast from the starting meadow toward the inn at 6 E, 15 N. Mirror Lake lies near 64 W, 64 S. In source coordinates, one east metre is +100 Unreal Y and one south metre is -100 Unreal X.

## Scope of this build

| Area | Implemented in source | Remaining work |
| --- | --- | --- |
| Landscape | Original height function, streamed 32 m tiles, four regions, trees and sea | Photogrammetry, grass, foliage LOD, rivers with currents and waterfalls |
| Player | CharacterMovement, procedural limb posing, glider, swimming, tree ascent, camera modes and hatchet | Skeletal rig, motion capture, facial animation, hair, detailed equipment |
| Wildlife | Deer, wolf and tiger with wandering, flight response and procedural vertex poses | Anatomical rigs, more behaviours, ecosystem and species distribution |
| Village | Alder Crown buildings, furnishings from original meshes, inn door and tree harvesting | Full interiors, destruction, additional towns and transport |
| Society | Four occupations, simple day schedules, interaction counters, bakery purchases, changing stocks, alliances, conflict, population movement and control | Individual migration, persistent relationships, campaigns and physical border changes |
| Atmosphere | Sun cycle, sky, clouds, fog, wetness, wind sway, global snow blend | Local snow depth, precipitation, lightning, soundscape |
| Other worlds | Fantasy coast only | Space, cyber city and code world remain in the browser game |

Encounters use timed poses and camera selection with cover checks. Nearby agents flinch or scatter. These are nonlethal effects with no damage, loot or projectile simulation. Gulls and butterflies inhabit the starting coast.

Simulation state lasts for one play session. The source meshes retain the original stylized art. The weather and animation systems are preliminary. No third-party premium assets have been bundled.

## Tests and asset pipeline

Run from the root with a C++17 compiler and Python 3

```sh
g++ -std=c++17 Tests/core.cpp -o /tmp/eversince-core
/tmp/eversince-core
g++ -std=c++17 Tests/motion.cpp -o /tmp/eversince-motion && /tmp/eversince-motion
python3 Tests/assets.py
```

Run `python Tools/details.py` to regenerate the cuff, cable, lantern, butterfly and meadow meshes.

The tests compare 1,149 original terrain samples, advance the four-state simulation 10,000 turns, and validate the mesh data and texture files. They do not compile Unreal modules.

The original art is exported from the linked browser commit. The resulting data is already included. To rebuild with Python Playwright and its Chromium installation, run `python Tools/export.py ../game` with that checkout alongside this one. Set CHROMIUM to override the browser executable.

The EVM1 format uses little-endian uint32 vertex and index counts after the four-byte signature. Each vertex contains three float32 coordinates in centimetres, four colour bytes and two normalized uint16 texture coordinates. Alpha stores portrait weight (0–127) or cape fabric (255). Triangle indices are uint16. The runtime shares source geometry, streams collision tiles and updates nearby character poses. The original source models have no skeletons.

## First editor check

1. Confirm all five materials compile and the ranger appears above the ground. Verify first person and chase camera transitions.
2. Walk to the inn, open the door, cross the threshold and return. Test trading at the market and harvesting away from town.
3. Glide through successive tile boundaries, descend offshore and swim back. Check collision at tile edges.
4. Try pulling towards the keep in all three views. Release midway and press G. Verify the cable clears on water entry.
5. Check reaction timing, cover, alternating hands and reload interruption by grappling.
6. Inspect the render and game thread times with `stat unit` and `stat gpu` before raising foliage density or adding production assets.
