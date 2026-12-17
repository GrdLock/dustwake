<h1 align="center">Dustwake · World Series</h1>

<p align="center"><b>Single-player antigravity racing for Windows</b><br>
10 tracks &nbsp;·&nbsp; 6 craft &nbsp;·&nbsp; 5 rivals &nbsp;·&nbsp; Unreal Engine 5.8</p>

![A red twin-engine racer lines up with the first boost strip as the field enters the sandstone towers of Caldera Run.](Docs/Screenshots/CalderaRun.png)

You start sixth. The first boost strip is straight ahead, and five other pilots have the same idea. Take the inside line, save your boost for the exit, or follow the pack into the canyon and try to beat them to the next jump.

[Windows releases](https://github.com/GrdLock/dustwake/releases) · [Player guide](Docs/Playing.md) · [Build from source](#build-from-source) · [Test results](Docs/Testing/ReleaseCheck.md) · [Credits](CREDITS.md)

## Your first race

For a packaged build, extract the entire **Dustwake-Windows.zip** archive and run **Dustwake.exe** beside the `Engine` and `Dustwake` folders. The Windows x64 build includes the Unreal runtime and uses DirectX 12. GitHub's automatic source archives are for development.

Choose **Single Race → Caldera Run**. Hold the throttle through the countdown. Cyan chevrons refill your boost, amber ramps launch your craft above 179 MPH, and the airbrake helps you hold a tight corner.

| Action | Keyboard | Controller |
| --- | --- | --- |
| Accelerate | W / ↑ | Right trigger |
| Steer | A and D / ← and → | Left stick |
| Airbrake | S / ↓ | Left trigger |
| Boost | Space / Left Shift | A / Cross |
| Pause | P / Esc | Start |

Remap keys in **Settings → Key bindings**. For a lighter graphics load, try **Balanced** detail at **85%** render scale.

## From the ice fields to the night race

| Polar Rift | Signal Heights |
| :---: | :---: |
| [![Racing among blue ice spires on Polar Rift](Docs/Screenshots/PolarRift.png)](Docs/Screenshots/PolarRift.png) | [![Three craft running side by side through a magenta metro tunnel](Docs/Screenshots/Series5Tunnel.png)](Docs/Screenshots/Series5Tunnel.png) |
| **Breakwater** | **Spore Hollow** |
| [![Approaching a lighthouse on the coastal bridge at Breakwater](Docs/Screenshots/Series8Grid.png)](Docs/Screenshots/Series8Grid.png) | [![A boost strip beneath the glowing caps of Spore Hollow](Docs/Screenshots/SporeHollow.png)](Docs/Screenshots/SporeHollow.png) |

All screenshots come from the game. Select a screenshot to see it at full size.

**Circuit** runs ten three-lap events. Earn points at every finish and take the overall lead to win the cup and a 2,000-credit bonus. **Single Race** opens every course immediately. It pays credits and records your best times without changing your circuit standings.

<details>
<summary><strong>Explore the ten rounds</strong></summary>

| Round | Course | Difficulty | Landmarks |
| ---: | --- | :---: | --- |
| 01 | Caldera Run | 1/5 | Sandstone narrows and rock tunnels |
| 02 | Salt Meridian | 1/5 | Wind turbines and solar galleries |
| 03 | Pine Divide | 2/5 | Fir forests and timber viaducts |
| 04 | Kiln Nine | 2/5 | Slag fields and blast furnaces |
| 05 | Polar Rift | 3/5 | Crystal spires and ice caves |
| 06 | Signal Heights | 3/5 | Neon towers and metro tunnels |
| 07 | Saffron Gate | 4/5 | Monoliths and vaulted temples |
| 08 | Spore Hollow | 4/5 | Glowing fungi and basalt caverns |
| 09 | Breakwater | 5/5 | Sea bridges and wave shelters |
| 10 | Helix Core | 5/5 | Reactor rings and launch tubes |

</details>

## Build your garage

![The garage shows a Vector S with paint, trim and upgrade options.](Docs/Screenshots/Garage.png)

Start with the **Kestrel GT** for balanced handling, try the **Vector S** for tighter steering, or take the **Comet RS** for its higher boost speed. Each craft keeps its own paint, trim and three upgrade paths.

- **Drive** improves acceleration and cruising speed.
- **Handling** sharpens steering response.
- **Boost** raises peak speed and shortens recharge time.

Your garage carries over between modes and seasons. The Windows release saves locally in `%LOCALAPPDATA%\Dustwake\Saved`. See the [player guide](Docs/Playing.md#career-and-settings) for backups and transfers.

## Build from source

Use Windows, Git LFS, Unreal Engine 5.8, the Visual Studio C++ game development tools and a Windows SDK. Development builds have been tested with Unreal Engine 5.8.3. The large assets are stored in Git LFS.

```powershell
git lfs install
git clone https://github.com/GrdLock/dustwake.git
Set-Location dustwake
git lfs pull
git lfs fsck
.\Play.cmd rebuild
```

Use `Play.cmd` for later launches. If Unreal is installed outside its standard location, set `DUSTWAKE_UE` to the directory containing `Engine`. The empty Entry map is intentional. Dustwake builds the track, craft, lighting and chase camera at runtime.

[Development and packaging](Docs/Development.md) covers Windows builds, asset generation and automated races. The [release checks](Docs/Testing/ReleaseCheck.md) document tested configurations and remaining playtests.

## Report a problem

[Open an issue](https://github.com/GrdLock/dustwake/issues) with the course, craft, game mode, difficulty and steps to reproduce it. For rendering issues, include your GPU, display settings and a screenshot.

## Acknowledgements

The game uses processed CC0 field recordings and surface scans. [Asset credits](CREDITS.md) lists the original artists, recordings and materials.
