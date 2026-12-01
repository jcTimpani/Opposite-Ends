# Opposite Ends — Audio

Uses Windows XAudio2, already linked by the existing x64 Visual Studio project. No additional package is required.

Open `OppositeEnds.sln` in Visual Studio 2022, select **x64**, build, then run. Keep `Media/Audio` in the repository. The audio loader searches the working directory and three parent directories, matching the level loader. Missing/unsupported audio files or initialization failures are non-fatal and log to the Visual Studio Output window.

| File | Trigger |
| --- | --- |
| menu_music.wav | Loop on all menu pages |
| gameplay_music.wav | Loop while playing a level |
| click.wav | Menu actions and hint/route/fog controls |
| move.wav | Successful normal movement |
| blocked.wav | Rejected movement |
| death.wav | Level loss, once per loss |
| win.wav | Level completion, once per win |
| reset.wav | Reset with R |
| undo.wav | Successful undo with Z |
| crate.wav | Crate displacement |
| portal.wav | Astronaut moves from a portal to a destination |
| ice.wav | Astronaut moves toward an ice tile |
| goal.wav | An astronaut reaches their own goal |
| door.wav | Door changes between open and closed |

Menu and gameplay tracks switch automatically. Music stops for a win/loss so the result cue can be heard, and resumes on reset, next level, or return to menu. One primary movement cue plays per input; goal and door cues may layer. Special movement cues use before/after board observations, not changes to board rules. Settings has independent MUSIC and SFX toggles (session only).

## Customize

All WAVs are original synthesized assets, without external samples. Replace any file with an uncompressed 16-bit PCM WAV, mono or stereo, 8–48 kHz; preserve filenames. Use loop-ready music. Gains are in `OppositeEnds/AudioManager.cpp`. `tools/GenerateAudio.py` rebuilds the assets using Python and NumPy; Python is not needed to build or play.

## Windows smoke test

1. Start the game: check looping menu music and clicks on Settings, How To Play and Level Select.
2. Toggle music and SFX independently.
3. Play a level: gameplay music replaces menu music. Move, hit a wall, undo and reset.
4. Try crates, portals, ice, doors and individual goals where present.
5. Step into empty space, then reset; check one death cue, then gameplay music.
6. Complete a level; check one victory cue, then advance or return to menu.
7. Close the game and confirm it exits normally.

Portable gameplay tests: `sh tests/run_portable_tests.sh`. These do not exercise Windows audio playback. The full Visual Studio build and listening tests require Windows with LARC installed.
