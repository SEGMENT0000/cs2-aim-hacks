# RHYS AIM — README (for my girl)

## KEYS (only 3, work anywhere)
- **Right-Ctrl** = show/hide menu
- **F7** = aim ON/OFF (OFF = legit mode, nothing moves)
- **F6** = autofire ON/OFF (fires when locked tight on visible enemy)
- Menu checkbox **fire-mode** = aim only while holding Mouse1 (spray transfer)

## BEHAVIOR
- Overlay is global, always on top. The AIM itself only pulls while
  CS2 is focused — tab out and your cursor is untouched.
- Menu starts **hidden**. `eyes: N visible` = locking.
  `eyes: 0` = look AT an enemy.

## RUN
1. Start CS2, join a match.
2. Right-click `aim.exe` → **Run as administrator**.
3. Right-Ctrl for menu. F7 aim ON. Point near an enemy — it pulls.
4. Menu `eyes:` line shows what the cheat sees:
   - green `N visible` = locking. orange `0 visible` = look AT an enemy.

## COMPILE (build it yourself after any change)
1. Install: Visual Studio (2022+) + **Desktop development with C++**
   + Windows SDK. ImGui sources live in `AIM/imgui` already.
2. Open a shell in `AIM/` and run:
   ```
   "C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe" aim.vcxproj /p:Configuration=Release /p:Platform=x64
   ```
    (If VS installed elsewhere, find your own `MSBuild.exe` — same command.)
3. Output: `aim.exe` in this folder. Close the running aim first
   (Task Manager) or Windows locks the file and the build fails.

## WHEN CS2 UPDATES (new offsets)
Symptoms: menu opens but `eyes: 0` forever, or attach prints garbage.
The exe now auto-loads offsets every launch — no rebuild needed:
1. With CS2 running (main menu is enough), run `cs2-dumper.exe`.
   It refreshes `output/offsets.json` + `output/client_dll.json`.
2. Relaunch `aim.exe`. Watch the console: `[off]`
   lines show each value picked up, `refreshed N value(s)` at the end.
3. If a json is missing, the exe tries running `cs2-dumper.exe`
   itself once, then falls back to last-known numbers so it never
   dies outright. If eyes still 0, paste me the new
   `offsets.json` + what `cs2-dumper.log` says and I rebind it for you.

## TUNE IT
- Reach small + glide high + snap low = innocent. Reverse = blatant.
- Autofire delay 120ms human, 60 spicy. Radius 10 surer, 20 looser.
- RESET ALL button restores tunes, never touches on/off switches.

## SAFETY (straight)
External read-only + mouse clicks. No DLL, no hooks, no writes.
Nothing is undetectable — keep settings boring, F7 off when spectated,
don't track through smokes (it can't see, neither should you).
