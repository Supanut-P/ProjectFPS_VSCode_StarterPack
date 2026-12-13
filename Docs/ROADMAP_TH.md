# ProjectFPS — Roadmap

## รุ่นทดสอบ 1.1.0

Warehouse Duel ใช้กติกา 1 ต่อ 1 เล่นผ่าน Tailscale มีสนามซ้อมและระบบ GP ในเครื่อง ร้านค้าและคลังมี 24 รุ่นพร้อมสกิน โปรไฟล์เก็บเลเวล ยศ สถิติ และภารกิจรายวัน ดูวิธีบิลด์และทดสอบใน [README](../README.md) ขั้นตรวจรับที่ต้องใช้สองเครื่องคือการเล่นผ่าน Tailscale คนละเครือข่าย

## แนวทางเดิมของ Starter Pack

เป้าหมายสมมติสำหรับต้นแบบ: Windows PC, 2 ทีม, Team Deathmatch, 1 map; เริ่มทดสอบ 2 Players แล้วค่อยเพิ่มเป้าหมายจำนวนผู้เล่น ไม่ได้กำหนด 5v5 หรือระบบอาวุธเป็นข้อผูกมัด

| Phase | งานหลัก | เกณฑ์ผ่าน |
|---|---|---|
| 0 Foundation | UE C++ template, VS Code, Git LFS | ทั้งสองเครื่อง Clone, Compile และเปิด project ได้ |
| 1 Network | ทดสอบ PIE 2 Players, movement | ผู้เล่นเห็นกันและเคลื่อนที่ถูกต้อง |
| 2 Gameplay | Health, damage, weapon, respawn | Server ตัดสินข้อมูลสำคัญ; Client ทั้งคู่เห็นผลตรงกัน |
| 3 Match | Team, score, timer, win/lose | จบรอบและเริ่มรอบใหม่ได้ |
| 4 Online | Menu, host/join, session | สองเครื่องเข้า session เดียวกันได้ |
| 5 Art | Greybox, mesh, animation, audio, UI | ฉากเล่นได้และสิทธิ์ Asset ครบ |
| 6 Release | Packaging, profiling, QA | Build ที่แจกทดสอบได้; มีรายการปัญหาคงเหลือ |

## โครงสร้างเป้าหมาย (ไม่ต้องสร้างทุกโฟลเดอร์ทันที)

```
ProjectFPS/
  ProjectFPS.uproject
  Config/
  Source/ProjectFPS/
    Core/
    Character/
    Combat/
    Weapons/
    Components/
    GameModes/
    Networking/
    UI/
  Content/ProjectFPS/
    Core/
    Characters/
    Weapons/
    Animations/
    Maps/{MainMenu,Lobby,Gameplay,Dev}/
    Environment/
    Materials/
    Textures/
    Audio/
    VFX/
    UI/
    Input/
    Data/
  Docs/
```

โครงสร้างที่ Unreal Template สร้างมาให้ เช่น Content/FirstPerson และ Source/ProjectFPS ให้คงไว้ก่อน ไม่ต้องย้าย asset เดิมจนกว่าจะเข้าใจ references

## Unreal classes ที่จะสร้างภายหลัง

- FPSCharacter — ตัวละครและ input
- FPSPlayerController — ควบคุมผู้เล่น
- FPSGameMode — กติกาบน server
- FPSGameState — สถานะการแข่งขันที่ replicate
- FPSPlayerState — ทีม/คะแนนที่ replicate
- HealthComponent — HP, damage และ death
- WeaponBase / CombatComponent — ระบบอาวุธและการต่อสู้ในเกม
- SessionSubsystem — host/join ในอนาคต
- UMG HUD — แสดงข้อมูลจากสถานะที่ replicate

เกมใช้ server-authoritative เป็นหลัก เริ่มจาก Unreal replication/RPC ไม่ต้องสร้าง REST backend ก่อน

## Phase 0 checklist

- [ ] Engine และ plugin versions ตรงกัน
- [ ] MSVC + SDK ผ่าน UBT
- [ ] สร้าง C++ First Person Project
- [ ] VS Code workspace และ Editor target build ผ่าน
- [ ] Git LFS ทำงานก่อน initial commit
- [ ] Repo private และเพื่อน Clone ได้
- [ ] PIE 2 Players เปิดได้
- [ ] แบ่งเจ้าของ Map และ Blueprint
