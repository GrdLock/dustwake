# Development and releases

## Build layout

Open the project at the repository root. Keep source code, shared configuration and asset inputs in Git. Leave local saves, executables, build outputs, caches and release archives in the ignored locations. The playable release and source edition use separate profiles. Always close the game and back up the destination profile before transferring saves.

The packaged game uses the Unreal assets in Content/Surfaces. The editor game also reads the processed .dwmap inputs at runtime. Keep them synchronized when changing the art. The optional low-resolution examples in Tools/Maps support the original material generator. Existing texture packages may retain their original Windows import path in Unreal metadata. That field is not needed for playback.

## Preparing Windows builds

1. Run `git lfs pull` and `git lfs fsck` from a clean checkout. Verify that Config/DefaultEngine.ini contains no local file-server token.
2. Run `python Tools/BuildWindows.py --output Builds --prepare-only` to check the source project before starting a long build. It stages the ten venue previews, binary course, two sound banks, configuration, source and 19 Unreal surface assets.
3. Omit `--prepare-only` to build the editor module, cook and package for Windows. The resulting folder is Archive/Windows under a unique DW-* folder. If Windows path lengths cause trouble, use a short writable output path such as D:\DWBuild.
4. Launch the package from a fresh extraction. Check audio, menu navigation, keyboard and controller input, a race finish, display changes and career recovery. Test on a second Windows PC before public distribution.
5. For a release, ZIP the complete Windows directory with its notices and credits. Attach the tested ZIP and its SHA-256 checksum to a GitHub Release. Do not upload the local Builds folder or the development profile.

To regenerate surface assets after editing the maps, add `--regenerate-surfaces` to the packaging command. This opt-in path exports PNGs and invokes Unreal`s Python importer inside the staging copy. Inspect the generated surfaces before promoting them back to Content/Surfaces. Never commit machine-specific credentials.

## Project notes


Single Race shows a photo from each track alongside its route map. Course introductions show the selected vehicle and personal best. Press Enter or the lower face button to advance early. Crossing the line starts a split display. On lap three the signed time compares lap two with lap one. Negative times indicate an improvement.

The ten `Content/Circuit/TourNN.dwpreview` files are 1280 × 720 PNG images rendered by the game. To refresh them, use the HUD-free `Saved/Screenshots/SeriesNCard.png` files from a full test run. Number courses from 0 through 9. Run the automated test with both `-DustwakeDemo` and `-DustwakeBenchmark` to time a stretch around the first tunnel on lap two of each course. The log includes average frame rate, 95th and 99th percentile frame times in milliseconds, and counts of frames longer than 50 ms. Only the measured sections run in real time.

The engine Entry map is intentionally empty. The game creates the course, ships, lighting and chase camera at runtime. The four 4096 × 4096 terrain maps load in the standalone editor game. Vehicle paint, brushed metal and airborne dust use 2048 × 2048 maps. The six ships have individual tail and engine details. Jet color carries through from the turbine to the exhaust trail and its reflected light on the course. Rendering defaults to 100% resolution with 16× anisotropic texture filtering. The original 1024 × 1024 textures remain available for editing. Logs are in Saved/Logs.

The game data ships with the repository through Git LFS. Compile the editor module locally. The following authoring tools are optional.

- `Tools/Bake.cjs` generates the original circuit and vehicle geometry with Node.js. Use a 4 GB heap for regeneration. The 32468 format shares terrain vertices and stores separate triangle indices for the rock and sand sections. Sand spans the full track width. Its UV mapping in Bake.cjs and tangent calculation in Race.cpp use the same world coordinates. Keep the module and course file together. Large formations use a separate stepped rock generator with a track clearance check. Run `node Tools/Bake.cjs --check-sand` to check the winding, texture orientation, vertex sharing and section joins without writing the course.
- `Tools/Finish.py` produces the vehicle surface and dust maps with NumPy and OpenCV.
- `Tools/Erosion.py` generates the sand and sandstone relief maps with NumPy and OpenCV. Pass --sand-only or --rock-only after the scan folder to regenerate one surface. `Tools/Textures.py` uses NumPy and Pillow to recreate the source PNGs. `Tools/Materials.py` builds missing Unreal material assets in the editor.
- `Tools/Afterburn.py` generates the original stereo score. `Tools/Ignition.py` creates a stereo sound bank from jet and impact recordings. See [CREDITS.md](../CREDITS.md) for the recorded and scanned source assets and rebuilding notes. The game mixes throttle, nearby engines, impacts, boost and tunnel reflections in `Source/Dustwake/TrackAudio.inl`.
- Run the project with UnrealEditor and `-game -DustwakeDemo` to exercise the Sport circuit, both lanes, display settings, a garage purchase, backup recovery and a Single Race. It uses Saved/SeasonTest.dw and Saved/DisplayTest.ini. The test deliberately damages the test record after round ten, checks recovery and logs the result. It writes captures to Saved/Screenshots. A five-second driving sample uses game time and records elapsed wall time. The rest of the races use accelerated simulation with steps of at most 1/120 second.
- Galleries.inl builds each venue's split and route markers. Display.inl manages quality and window options. The covered route has a different roof, support structure or divider for each venue. Both paths have boost pads at different points in the split.
- Source/Dustwake/Season.inl defines course geometry parameters, handling values and key choices. Routes.inl assembles the nine additional venues. Landscape.inl builds terrain and ridgelines. Landmarks.inl and Places.inl add local scenery, buildings and larger installations. Stadium.inl builds grandstands, bridges and animated accelerator rings. Career.inl handles menus, persistence and progression. Interface.inl renders the front end.
- Running from source requires the installed Unreal editor. The separate Dustwake-Windows download includes the game runtime. Its saves live in `%LOCALAPPDATA%\Dustwake\Saved`. With the game closed, you can copy Season.dw and Season.dw.bak between the two editions. Back up existing profiles first.
