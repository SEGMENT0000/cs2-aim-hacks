# CS2 Aim — build & run (for my girl)

## What NumLock does
- NumLock ON = menu visible. NumLock OFF = menu hidden, aim keeps running.
- Toggle any time. Aim never stops unless you close the exe.

## 1. Requirements (one-time)
- Visual Studio 2022 + "Desktop development with C++" + Windows 11 SDK
- Dear ImGui sources (docking branch): https://github.com/ocornut/imgui
  - Copy `imgui/` folder next to `cheat/` OR add as include path.

## 2. Build
1. Open Visual Studio -> Create new project -> Windows Desktop Application (C++), name it `aim`, location `C:\Users\SEGMENT\Downloads\AIM\`.
2. Add existing files from `cheat/`: `main.cpp`, `memory.h`, `sdk.h`, `aim.h`, `overlay.h`.
3. Add ImGui sources to the project:
   `imgui.cpp`, `imgui_draw.cpp`, `imgui_tables.cpp`, `imgui_widgets.cpp`,
   `backends/imgui_impl_win32.cpp`, `backends/imgui_impl_dx11.cpp`.
4. Add include dirs: path to `cheat/` and path to `imgui/` root.
5. Link: `d3d11.lib`, `dwmapi.lib` (Project Properties -> Linker -> Input).
6. Set config: **Release x64**.
7. Build (Ctrl+Shift+B). Output: `aim.exe`.

## 3. Run
1. Launch CS2, join a match (or bots first to test).
2. Run `aim.exe` **as Administrator** (right-click -> Run as administrator).
   - Needed so ReadProcessMemory + mouse_event reach the game.
3. Press **NumLock** to show/hide the menu.
4. Tune: FOV / Smooth / Assist / Bone height / Lock key.
5. Hold your lock key (default Mouse5) for hard lock, release for soft magnet.

## 4. After every CS2 patch
1. Run `cs2-dumper.exe` again (it refreshes `output/`).
2. Open `output/offsets.json`, copy fresh values into `cheat/sdk.h`:
   `dwEntityList`, `dwLocalPlayerPawn`, `dwViewMatrix`.
3. Rebuild Release x64. Done.

## 5. If aim misses / reads wrong
- Health or team wrong: schema shifted — open `output/client_dll.json`,
  find `C_BaseEntity` -> `m_iHealth` / `m_iTeamNum`, update `sdk.h`.
- Shooting over heads: lower Bone height to ~55. Under chin: raise to ~64.
- Snappy/inhuman: raise Smooth to 10-12. Too weak: lower to 5-6.
