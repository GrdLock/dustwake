# Dustwake asset credits

The game uses material and sound sources released under [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/). The six recordings were cut, filtered, resampled and layered for the game. The scans were combined into 4K color and normal maps with relief, weathering and position-dependent mapping.

## Freesound recordings

- qubodup • [F-15 Launch](https://freesound.org/people/qubodup/sounds/187708/), [Idle F-22 Jet Plane](https://freesound.org/people/qubodup/sounds/187734/), [Jet Turbine Noise](https://freesound.org/people/qubodup/sounds/205581/)
- SamsterBirdies • [Scrap metal dropping / crashing](https://freesound.org/people/SamsterBirdies/sounds/587443/)
- xkeril • [Big falling debris](https://freesound.org/people/xkeril/sounds/703247/)
- squareal • [Car Crash](https://freesound.org/people/squareal/sounds/237375/)

## Poly Haven surfaces

- Rohit Seervi • [Red Sand](https://polyhaven.com/a/red_sand)
- Rob Tuytel • [Sand 01](https://polyhaven.com/a/sand_01)
- Dario Barresi • [Gravelly Sand](https://polyhaven.com/a/gravelly_sand)
- James Ray Cock, Jenelle van Heerden and Dario Barresi • [Cliff Side](https://polyhaven.com/a/cliff_side)
- Greg Zaal and Dario Barresi • [Rock Face](https://polyhaven.com/a/rock_face)
- Dimitrios Savva and Dario Barresi • [Rock Boulder Cracked](https://polyhaven.com/a/rock_boulder_cracked)

## Rebuilding the material maps and samples

The game includes the processed files. These instructions only apply if you want to rerun the authoring scripts. Supply a directory of original source assets as the first argument to each Python script.

- Ignition.py takes stereo signed 16-bit WAV files at 48 kHz named with their Freesound IDs, such as `187708.wav`. The timing was authored with the high-quality Freesound MP3 previews decoded using FFmpeg.
- Erosion.py takes Poly Haven 2K JPEG diffuse and DirectX normal maps. Use filenames like `red_sand_Diffuse.jpg` and `red_sand_nor_dx.jpg` with the corresponding asset ID from each link.
