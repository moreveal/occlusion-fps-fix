# Occlusion FPS Fix

A standalone ASI for GTA San Andreas 1.0 US. It fixes the FPS drop near the center of the map caused by empty occluders left behind by SA-MP's `RemoveBuildingForPlayer`. Server map edits and normal occlusion continue to work.

## Installation

Requires an ASI loader. Place `OcclusionFpsFix.asi` next to `gta_sa.exe` and launch the game. The fix works independently of the server.

## Build

Use CMake and the Win32 MSVC toolchain.

```powershell
cmake -S . -B build -A Win32
cmake --build build --config Release
```

Output is `build/Release/OcclusionFpsFix.asi`.

[MIT License](LICENSE)
