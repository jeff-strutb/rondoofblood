# Rondo of Blood on NativePCE: building and running

Verifier's record (`n-verify`). Engine: `/home/strutb/projects/strutb/nativepce` (API 1.2, `bac5b66`), never changed from
here. Each entry below gives the command and its result; nothing is listed as built until it was.

## Configure and build (prepared 2026-11-30, from `docs/nativepce.md`, `cmake/NpceGame.cmake`, `tools/npce-build`)

`native/rondo/CMakeLists.txt` adds the engine from `NPCE_ROOT` and calls `npce_game()`. Out of tree, from the repository
root, every command through the shared CPU queue (4 cores and 2G for a build, 2 cores and 1G for a run):

```bash
~/.claude/bin/cpu-run -j 4 -m 2G -- sh -c 'cmake -S native/rondo -B build/rondo/native/headless -G Ninja -DCMAKE_BUILD_TYPE=Release -DNPCE_ROOT=/home/strutb/projects/strutb/nativepce -DNPCE_HOST=null -DNPCE_RENDER=none && cmake --build build/rondo/native/headless -j "$CPU_RUN_JOBS"'
```

```bash
~/.claude/bin/cpu-run -j 4 -m 2G -- sh -c 'cmake -S native/rondo -B build/rondo/native/linux -G Ninja -DCMAKE_BUILD_TYPE=Release -DNPCE_ROOT=/home/strutb/projects/strutb/nativepce -DNPCE_HOST=linux -DNPCE_RENDER=vulkan && cmake --build build/rondo/native/linux -j "$CPU_RUN_JOBS"'
```

These are the lines `tools/npce-build headless|linux native/rondo` runs, except that it builds into
`native/rondo/build/PLATFORM`; the lines above keep the build under `build/rondo/native/`. Headless run, and a window run
ended by `timeout` (exit 124):

```bash
mkdir -p build/rondo/native/shots-headless && (cd build/rondo/native/headless && ~/.claude/bin/cpu-run -j 2 -m 1G -- timeout 120 ./rondo --headless --updates 120 --shots ../shots-headless)
```

```bash
(cd build/rondo/native/linux && ~/.claude/bin/cpu-run -j 2 -m 1G -- timeout 8 ./rondo)
```

(The headless flags are those of nativeshvc's Aladdin build; they are confirmed against nativepce's `docs/api.md` when the
first build runs, and corrected here.)

## Dependencies on this machine (checked 2026-11-30)

| Needed | State |
|---|---|
| cmake 4.2.3 (3.16+), ninja 1.13.2, gcc 15.2.0, python3 | present |
| Vulkan headers (`/usr/include/vulkan`, `vk_video`) | present, so `NPCE_VULKAN_INCLUDE` is not needed |
| Vulkan loader and driver | present: `libvulkan.so.1`; Mesa Dozen ICD (`/etc/vulkan/icd.d/dzn_icd.x86_64.json`, `/opt/mesa-dzn`), lavapipe, RADV |
| Linux host's libraries (`libX11.so.6`, `libasound.so.2`, `libvulkan.so.1`) | present; the host loads them with `dlopen`, so no development packages are needed (ALSA's `asoundlib.h` is absent and not required) |
| The engine's own shaders | precompiled in the engine (`src/render/vulkan/rr_spv.h`); no shader toolchain is needed unless the game passes `SHADERS` |
| `glslangValidator`, `spirv-cross`, `spirv-val` (for `tools/npce-shaders`, only if the game has `SHADERS`) | present |
| `glslc` | missing; not used by the engine's tools |
| `dxc` | missing; only a Direct3D 12 build needs it (Windows), not Linux or headless |
| Python for `tools/npce-icons` (the icon, `ICON icon/icon.png`) | present (`python3`); whether it needs Pillow is confirmed at the first build |

## Not on this machine (2026-11-30)

Blocked until Jeff supplies them; any run that needs one is recorded here as blocked and reported:

- the disc's Redump set under `references/` (`tools/rondo/disc.py`): the asset extractor and the recorder;
- a System Card 3.0 (J) image: the extractor's font glyphs (decision 5) and the recorder;
- a Beetle PCE libretro core: the recorder.

## Builds and runs

None yet. Waiting for `n-setup`'s stage 0 commit (branch `claude/n-setup-1d1642`).
