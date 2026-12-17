# ProjectFPS · Warehouse Duel

เกมดวล 1 ต่อ 1 สำหรับ Windows PC สร้างด้วย Unreal Engine 5.9.0 โปรเจกต์ยังใช้ชื่อ `MyProject.uproject` และโมดูล MyProject เพื่อรักษา references ของ Blueprint เดิม

**รุ่นทดสอบ 1.4.0** มีร้านค้า คลัง 24 โมเดล สกิน โปรไฟล์ในเครื่อง ยศ และภารกิจรายวัน เครื่องทั้งสองต้องใช้ชุดเกมเดียวกัน การทดสอบบนเครื่องเดียวไม่ยืนยันการเล่นข้ามบ้านผ่าน Tailscale

ดู [วิธีสร้างชุดกะเช้า](ArtSource/Dawn/README_TH.md) และ [หลักฐานการทดสอบ](Docs/QA_V1_4_TH.md)

## สร้างและปรับโมเดลด้วย Blender

อ่าน [วิธีตั้งค่า Blender Lab MCP และ Master Prompt ภาษาไทย](Docs/BLENDER_TH.md) สำหรับเครื่องพัฒนา ผู้เล่นใช้ชุด Windows ได้โดยไม่ต้องลง Blender

## ดูโกดังโดยไม่ต้องคอมไพล์ C++

ใช้ PowerShell ในโฟลเดอร์โปรเจกต์ที่มีไฟล์ Git LFS ครบและติดตั้ง UE 5.9 แล้ว

```powershell
.\Scripts\Build-Warehouse.ps1 -Target Check
.\Scripts\Preview-Warehouse.ps1
```

สคริปต์แยกฉากลง Saved/WarehousePreview แล้วเปิดด้วย Unreal ในโหมดสำรวจ ใช้ WASD และเมาส์ ปิดหน้าต่างด้วย Alt+F4 ใส่ `-Capture` เพื่อบันทึกภาพทดสอบอัตโนมัติ โหมดนี้ดูได้เฉพาะงานฉาก ไม่มีเมนูและกติกาของเกม

## บิลด์และทดสอบเกม

- ใช้ Git LFS, Unreal Engine 5.9.0 และ Visual Studio Build Tools 2022 รุ่น 17.14 พร้อม MSVC 14.44.35211 ขึ้นไปในสาย 14.44, Windows SDK 10.0.26100, .NET Framework 4.8 SDK และ Targeting Pack ตามไฟล์ `.vsconfig`
- ปิด Editor ของโปรเจกต์นี้ก่อนบิลด์ ตรวจพื้นที่สำหรับ Intermediate, Saved และไฟล์ ZIP ทั้งฝั่งโปรเจกต์และไดรฟ์ปลายทาง
- หาก Engine อยู่ที่อื่น ใส่ `-Engine 'ไดเรกทอรีที่มี Build และ Binaries'` สคริปต์ไม่ติดตั้งซอฟต์แวร์และไม่แก้การตั้งค่าเครือข่าย

```powershell
.\Scripts\Build-Warehouse.ps1 -Target Editor
.\Scripts\Build-Warehouse.ps1 -Target Development
.\Scripts\Build-Warehouse.ps1 -Target Shipping
```

แต่ละคำสั่งบิลด์ Editor และเรียกชุดทดสอบ WarehouseDuel ก่อน แยกผลไปที่ Saved/DuelTests ส่วน Development และ Shipping จะทำ BuildCookRun แล้วบันทึกโฟลเดอร์ Windows และ ProjectFPS-v1.4.0-Windows.zip พร้อมคู่มือใน Packaged แยกตามเวลาที่สร้าง สามารถระบุไดรฟ์เก็บชุดแจกด้วย `-OutputRoot` ได้

ใน VS Code เปิดโฟลเดอร์โปรเจกต์แล้วกด Ctrl+Shift+B เพื่อสร้าง Development หรือเลือก Terminal → Run Task → Warehouse Duel · Shipping เพื่อสร้างชุดแจก งานทั้งสองเก็บไฟล์ใน `%USERPROFILE%\Documents\ProjectFPS-Builds` เพื่อประหยัดพื้นที่ไดรฟ์โปรเจกต์

### ทดสอบร้านค้าและเซฟ

ใช้ Terminal → Run Task → Warehouse Duel · Test shop and saves ระบุโฟลเดอร์ Windows จากชุด Development ล่าสุด ทดสอบที่ 1280×720 และ 1920×1080 พร้อมเปิดซ้ำและทดสอบไฟล์เสียในโปรไฟล์จำลอง ตรวจภาพและ log ใน Saved/DockChecks งาน Benchmark 1080p Medium ทดสอบโหมดซ้อมแยกต่างหาก โดยหมุนกล้อง 20 วินาทีหลังอุ่นเครื่องและบันทึก FPS กับเวลาเฟรมเปอร์เซ็นไทล์ที่ 95

รุ่น 1.4.0 ใช้แค็ตตาล็อก Content/Dawn/Kit/DA_Dawn และฉาก DawnDuelMenu กับ DawnWarehouse01 บิลด์จากไฟล์ Unreal ในโปรเจกต์ได้ทันที ดู [วิธีสร้างโมเดล SHIFT](ArtSource/Shift/README_TH.md) สำหรับงานศิลป์ แค็ตตาล็อก DA_Dock เดิมเป็นต้นทางของรหัส ราคา และค่าสถานะ

### ทดสอบ Multiplayer ในเครื่อง

ใช้ Terminal → Run Task → Warehouse Duel · Test multiplayer แล้วระบุโฟลเดอร์ Windows ของ Development หรือรันใน PowerShell

```powershell
$dev = Get-ChildItem "$env:USERPROFILE\Documents\ProjectFPS-Builds" -Directory -Filter 'Development-*' | Sort-Object Name -Descending | Select-Object -First 1
.\Scripts\Test-Dock.ps1 -GameDir (Join-Path $dev.FullName 'Windows')
.\Scripts\Test-Dock.ps1 -GameDir (Join-Path $dev.FullName 'Windows') -Benchmark
.\Scripts\Test-Multiplayer.ps1 -GameDir (Join-Path $dev.FullName 'Windows')
```

สคริปต์เปิดเกมสองโปรเซสผ่าน 127.0.0.1 แล้วเรียกสร้างห้องและเข้าห้องผ่านระบบเดียวกับเมนู เก็บผลใน Saved/DuelNetwork ทดสอบทั้งสองฝั่งชนะสลับกันด้วยการส่งเหตุการณ์จำลองเข้ากติกาฝั่งโฮสต์ รอบสุดท้ายย่นเวลาเพื่อตรวจผลเสมอ จากนั้นให้ผู้เข้าร่วมออกและตรวจว่าโฮสต์กลับไปซ้อมได้ โค้ดทดสอบนี้ถูกตัดออกจาก Shipping ต้องตรวจการควบคุมจริงและเครือข่ายข้ามบ้านแยกอีกครั้ง

## ตรวจรับ

1. เปิด DawnDuelMenu ใน Editor และเปิด DawnWarehouse01 แบบ Listen Server สองผู้เล่น ตรวจการเคลื่อนที่ HUD คะแนน และเวลาในทั้งสองหน้าต่าง
2. ทดสอบจากชุด Development สองโปรเซสผ่าน 127.0.0.1 แล้วตรวจกรณี IP ผิด ห้องเต็ม โฮสต์ออก เพื่อนหลุด และกลับเข้าห้อง
3. ตรวจว่าแต้มซ้อมถูกล้าง นับถอยหลัง 5 วินาที เริ่มที่ 100 HP เกิดใหม่ใน 3 วินาที จบที่ 10 แต้ม หรือครบ 5 นาทีทั้งกรณีคะแนนต่างและเสมอ ตรวจการเล่นใหม่ 3 แมตช์
4. แตก ZIP ของ Shipping บน Windows เครื่องที่สองที่ไม่มี Unreal Editor ทดสอบผ่าน Tailscale คนละเครือข่าย ตรวจฟอนต์ไทย การจำค่า และประสิทธิภาพเป้าหมาย 60 FPS ที่ 1080p Medium

[คู่มือผู้เล่น](Docs/README_TH.md) · [วิธีเล่น](Docs/HOW_TO_PLAY_TH.md) · [เชื่อมต่อเพื่อน](Docs/MULTIPLAYER_SETUP_TH.md) · [ที่มาของ Asset](Docs/ASSET_REGISTER.csv)

เมนูและ HUD รุ่นนี้ใช้ Slate ใน D2PlayerController กับ D2Lobby ส่วน BP_D2Character, WBP_HUD และ TestMap เก็บไว้สำหรับต้นแบบเดิม แผนที่สำหรับแพ็กเกมคือ DawnDuelMenu และ DawnWarehouse01
