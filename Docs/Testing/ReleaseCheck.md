# Dustwake release check

## Windows Shipping build

The game includes the Windows x64 runtime. The packaged executable ran the ten-round Sport circuit and a separate Kiln Nine race with an automated driver and an isolated profile. The test accelerates simulation in parts of each race. It produced 117 captures. The final save and backup passed checksum checks. Vector S retained its first Drive upgrade. The player finished with 75 circuit points and 5,690 credits. All ten courses recorded times.

The second run used the top-level launcher from a new extraction of the ZIP with a fresh profile. It opened at 1600 × 900, completed all eleven races and exited normally. Player finishes, points, credits and upgrades matched the first run. The first race time and some AI placings varied. In both runs the extra race added 650 credits and preserved all circuit standings.

Manual checks covered opening Single Race, selecting a venue, pausing, restarting, returning to the menu and exiting. The standalone game restored a saved 1280 × 720 Balanced preset at 85% render scale. Applying defaults in the pause menu changed the live viewport to 1600 × 900 at 100% scale and High detail.

| Round | Course | Circuit finish | Best time after both modes, first run |
|---:|---|---:|---:|
| 1 | Caldera Run | 1 / 6 | 2:09.54 |
| 2 | Salt Meridian | 2 / 6 | 2:13.80 |
| 3 | Pine Divide | 2 / 6 | 2:14.10 |
| 4 | Kiln Nine | 2 / 6 | 2:13.85 |
| 5 | Polar Rift | 3 / 6 | 2:13.77 |
| 6 | Signal Heights | 2 / 6 | 2:11.77 |
| 7 | Saffron Gate | 4 / 6 | 2:14.96 |
| 8 | Spore Hollow | 4 / 6 | 2:13.21 |
| 9 | Breakwater | 4 / 6 | 2:13.62 |
| 10 | Helix Core | 4 / 6 | 2:14.19 |

## Unreal development build

The 64-bit Windows development build runs in Unreal Engine 5.8.3 game mode. Two initial Sport circuits completed, each followed by a separate race on Kiln Nine. Both sessions finished with 75 circuit points. The test driver used Vector S, installed one drive upgrade after the third round and kept it in Single Race.

| Course | High, seconds | Balanced, seconds | Balanced finish | Circuit points |
|---|---:|---:|---:|---:|
| Caldera Run | 129.98 | 129.98 | 1 / 6 | 12 |
| Salt Meridian | 133.80 | 133.80 | 2 / 6 | 21 |
| Pine Divide | 134.10 | 134.10 | 2 / 6 | 30 |
| Kiln Nine | 133.85 | 133.85 | 2 / 6 | 39 |
| Polar Rift | 133.77 | 133.77 | 3 / 6 | 46 |
| Signal Heights | 131.77 | 131.77 | 2 / 6 | 55 |
| Saffron Gate | 134.96 | 134.96 | 4 / 6 | 60 |
| Spore Hollow | 133.21 | 133.21 | 4 / 6 | 65 |
| Breakwater | 133.62 | 133.62 | 4 / 6 | 70 |
| Helix Core | 134.19 | 134.19 | 4 / 6 | 75 |

These times use the in-game race clock. The automated driver steers toward the centre, takes a different lane on lap two and boosts periodically. Both runs reloaded 5,040 credits after the circuit, recovered from a damaged test record and finished with 5,690 credits after Single Race. The live player profile stayed byte-for-byte unchanged.

## Physics and opponent checks

The standalone test compiled the driving step from the game with simulated input and ran all ten tracks with all six vehicles. Each condition below covers 60 races. All 360 finished three laps. Fully upgraded times were faster in every paired test. Win counts describe this one driving strategy.

| Difficulty | Configuration | Wins | Mean finish | Mean time |
|---|---|---:|---:|---:|
| Rookie | Stock | 60 | 1.00 | 132.96 s |
| Rookie | Maximum | 60 | 1.00 | 126.49 s |
| Sport | Stock | 8 | 2.68 | 133.18 s |
| Sport | Maximum | 56 | 1.07 | 126.47 s |
| Pro | Stock | 0 | 5.80 | 133.16 s |
| Pro | Maximum | 14 | 2.68 | 126.73 s |

## Segment benchmarks

The updated menu build loaded all ten course previews and completed another Sport circuit, a backup recovery check and a Single Race with the upgrade installed. Real-time simulation ran on the approach to and inside the first tunnel on lap two. These short samples cover part of each track. The game used an RTX 3080, 1280 × 720, Balanced detail and 85% render scale. Other GPU activity was present at launch. Frame time percentiles are in milliseconds, with lower values indicating smoother motion.

| Course | Frames | Average FPS | P95 | P99 | Over 50 ms |
|---|---:|---:|---:|---:|---:|
| Caldera Run | 167 | 28.51 | 42.19 | 45.96 | 0 |
| Salt Meridian | 362 | 66.85 | 24.88 | 28.89 | 0 |
| Pine Divide | 433 | 75.01 | 19.79 | 23.25 | 0 |
| Kiln Nine | 592 | 109.17 | 12.87 | 14.56 | 0 |
| Polar Rift | 624 | 109.98 | 12.99 | 15.05 | 0 |
| Signal Heights | 339 | 72.84 | 20.57 | 23.89 | 0 |
| Saffron Gate | 378 | 77.00 | 20.03 | 21.97 | 0 |
| Spore Hollow | 609 | 114.63 | 12.43 | 14.01 | 0 |
| Breakwater | 367 | 66.87 | 24.65 | 27.96 | 0 |
| Helix Core | 323 | 74.54 | 19.88 | 23.42 | 0 |

## Outstanding release checks

- Testing took place on one Windows PC. A clean installation on a second machine with no Unreal development tools remains outstanding.
- A separate five-second Caldera Run start with the GPU available reached 57.6 FPS. A previous test with nearly exhausted GPU memory processed just 29 frames in 25.385 seconds. Sustained performance at the normal 1600 × 900 launch size remains to be checked.
- Manual checks remain for sustained throttle and steering, monitor switching, gamepad handling, loss of window focus and long play sessions. The automated driver supplies throttle internally. Short keyboard taps in the manual check did not produce sustained speed.

Both ZIP files passed integrity checks. Neither includes personal saves. The track guide uses Windows Shipping screenshots for current views and earlier development captures for comparisons.

Dustwake-Windows.zip SHA-256 `1693e834755e4d37d92678eb1cbda83ed1b930cdce8b79c70cc8f74562a86985`

Dustwake-UE5.8.zip SHA-256 `917f25a37ab2154cd2a6b9c577327f0a998dcd7a8bb512c0cbc3e805be307364`
