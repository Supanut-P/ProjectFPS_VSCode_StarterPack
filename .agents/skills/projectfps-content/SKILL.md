---
name: projectfps-content
description: Warehouse Duel maps, Unreal assets, Git LFS, preview, imports and cook references. ใช้เมื่อแก้ฉากโกดัง แผนที่ วัสดุ เสียง แอนิเมชัน หรือไฟล์ Asset หาย
---

# Unreal content

1. Check status for affected paths and ownership of shared binary assets. Inspect `.gitattributes` and `Docs/ASSET_REGISTER.csv`. Record origin, license, sharing terms and project path for new assets. Keep unverified third-party content outside the game.
2. Use the Unreal Editor or a verified Unreal asset tool for binary changes, moves and reference repair. Preserve World Partition external actors and objects. If the tool is unavailable, report the remaining Editor step. Never hand-edit package bytes or substitute LFS pointers for content.
3. Trace references through `Config/DefaultEngine.ini`, `Config/DefaultGame.ini`, `Source/MyProject/D2Match.h`, constructor paths and `Scripts/Build-Warehouse.ps1` including its explicit cook list. DuelMenu uses a camera actor. Warehouse01 uses PlayerStart tags A and B selected in `ChoosePlayerStart_Implementation`. Check spawn space and practice placement if layout changes.

Run from the repo root. Adjust asset paths to match the change.

```powershell
git check-attr filter -- Content/Maps/Warehouse01.umap Content/Dock/M_Hazard02.uasset
.\Scripts\Build-Warehouse.ps1 -Target Check
```

For an arena visual check use `.\Scripts\Preview-Warehouse.ps1 -Capture` and inspect the returned PNG. This creates a separate project under Saved/WarehousePreview with a subset of materials. If new dependencies are missing there, compare with the full game. Verify menu travel and packaged dependencies in a matching Development cook. Report header checks, visual inspection and cook results separately.
