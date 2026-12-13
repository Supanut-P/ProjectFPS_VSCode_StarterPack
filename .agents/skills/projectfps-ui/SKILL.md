---
name: projectfps-ui
description: Slate menus, Thai fonts, HUD, focus, options and results in ProjectFPS. ใช้เมื่อแก้เมนู หน้าจอ HUD ฟอนต์ไทย เมาส์ หรือการบันทึกการตั้งค่า
---

# Slate and Thai UI

Start with `Source/MyProject/D2PlayerController.cpp` and the screen enum in its header. The running game uses Slate. `Content/WBP_HUD.uasset` belongs to the prototype.

- Trace `BeginPlay` → `Show` → `BuildMenu` or `BuildHUD`. Check Escape navigation and `PlayerTick` phase changes. Keep viewport layers local to the player. Preserve `RemoveLayer` cleanup on replacement and `EndPlay`. Avoid capturing a pawn across respawns.
- Inspect address field focus, cursor visibility, movement/look suppression and game input restoration on every changed transition. Check solo and connected play. A local menu must not stop the host clock.
- Use the existing composite `Font` helper for Thai text. Check the Latin-only flag, line height, stacked vowels and tone marks, long error messages and button clipping. Keep NotoSansThai staging in `MyProject.Build.cs` and license notices in the package.
- Trace settings through `UD2GameInstance::Init` and `SaveOptions` in `D2GameInstance.cpp`. Check persistence after restarting with the same isolated test profile.

Run the Editor build for C++ changes. Inspect affected screens in the actual game at 1280×720 and target 1920×1080 when feasible. Use host and guest screenshots from the matching Development test for covered states. Exercise keyboard focus, Back/Escape, pause/resume and return to menu interactively. Record what was seen and what remains untested. Map preview and headless automation provide no UI acceptance.
