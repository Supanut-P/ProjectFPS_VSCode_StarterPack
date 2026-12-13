---
name: projectfps-gameplay
description: UE 5.9 gameplay C++, movement, Enhanced Input and Blueprint compatibility in Warehouse Duel. ใช้เมื่อแก้ตัวละคร การเคลื่อนที่ ปุ่มควบคุม หรือกติกาเกม
---

# Gameplay and input

Work from the project root under `Source/MyProject/`. Trace one action or state change from its producer to the on-screen result before choosing files.

- For player movement, check `D2Character.cpp` constructor asset paths, `PawnClientRestart` for local mapping context reinstallation and `SetupPlayerInputComponent` for bindings. Follow the action's value type and trigger phases through its handler. Check release and cancellation for held actions, including a menu opening while pressed.
- Check `CanAct`, controller input suppression in `D2PlayerController::Show` and game state `CanPlay` before changing an input binding. Verify behavior after possession and respawn. Escape is bound separately in the controller.
- For round rules start with `D2Match.h` constants and `AD2GameMode` transitions in `D2Match.cpp`. Read the multiplayer skill when changing shared state. Reconcile intended rule changes with tests, Thai player docs and UI literals.
- Preserve existing Blueprint references and serialized property names. Check reflected declarations in the matching header, keep its generated include last, and confirm new dependencies in `MyProject.Build.cs`. Blueprint defaults can override constructor defaults.

Run the Editor build and relevant WarehouseDuel tests. Add a focused case in `D2Tests.cpp` for deterministic logic. For controls, exercise press, hold, release, pause/resume and a fresh pawn in a playable session. The current host-address automation does not simulate player input.
