---
name: projectfps-build
description: Build, diagnose, run automation and package Warehouse Duel Win64 with the repository PowerShell scripts. ใช้เมื่อตรวจเครื่อง บิลด์ไม่ผ่าน อ่านล็อก ทดสอบ หรือทำ ZIP
---

# Win64 build and diagnosis

Use PowerShell at the project root. Read `Scripts/Build-Warehouse.ps1` for the active targets, `.vsconfig` and `README.md` for prerequisites. Use the smallest target that covers the task.

```powershell
.\Scripts\Build-Warehouse.ps1 -Target Check
```

- Check verifies UE 5.9 files, Thai font, config, required assets and package signatures. For a custom engine pass `-Engine` pointing to the folder containing Build and Binaries. Check does not compile or verify the complete compiler toolchain.
- Before compiling confirm this project's Editor is closed and check free space on the project and output drives. Preserve unsaved sessions. Use `-Target Editor` for MyProjectEditor and WarehouseDuel automation. For a requested game package, `-Target Development` or `-Target Shipping` already includes these steps. VS Code's default build packages Development.
- Match the new `Saved/DuelTests/<id>/index.json` to this run, using timestamps and test names. Check succeeded > 0, failed = 0 and notRun = 0. Report warnings. Inspect the first relevant UHT, compiler, linker, cook or runtime error before changing anything. Preserve evidence and avoid blanket cache cleanup.
- If present under the selected Engine's `Extras/AgentTools/Skills/`, consult the relevant local `SKILL.md` in `unreal-build-diagnosis`, `unreal-log-triage` or `unreal-headless-run` for deeper troubleshooting. Keep the repository targets and user approval boundaries.
- For packaging record the exact output directory, Windows executable, cooked containers, player docs, font notices and ZIP SHA256. Use the matching Development directory for loopback. Shipping omits the test driver. Keep external distribution and clean second-PC acceptance separate from a successful local build.
