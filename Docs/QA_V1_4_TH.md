# Warehouse Duel 1.4.0 · SHIFT กะเช้า

ตรวจในเครื่องวันที่ 17 ธันวาคม 2026 บนสาขา `codex/projectfps-v1` เริ่มจาก 1.3.0 ที่ `468a634` ดู [แผน](PLAN_V1_4_TH.md) และ [ผลแสงรอบแรก](QA_V1_4_PHASE1_TH.md) ไฟล์ใน Saved และโฟลเดอร์บิลด์เป็นหลักฐานเฉพาะเครื่อง

**ดูงานจากเกมจริง** เปิด [เทียบ 14 มุม](../Saved/DawnQA/Warehouse-Duel-140.html) ในเบราว์เซอร์ เลือกมุมแล้วลากเส้นแบ่ง ซ้ายเป็น 1.3.0 ขวาเป็น 1.4.0 หรือกดขาวดำเพื่อดูการแยกตัวคนออกจากพื้นหลัง ดู [คลิปมุมเรา](../Saved/DawnQA/Warehouse-Duel-140-Player.mp4) และ [มุมผู้สังเกตการณ์](../Saved/DawnQA/Warehouse-Duel-140-Observer.mp4) ประกอบ ทั้งสองไฟล์ไม่มีเสียง ยาว 6 วินาที 1280×720 ที่ 30 fps จาก 180 เฟรมจำลองต่อคลิป

ตรวจข้อมูลภาพใน HTML ตรงกับ PNG จากเกม 28 ภาพทุกไบต์ ตรวจเมนูมุมมอง ปุ่ม เส้นเลื่อน และขาวดำด้วย Node จำลอง DOM ภาพฝั่งละชุดเป็นคนละรอบเกม เวลา HUD และจังหวะท่ายืนอาจต่างกัน เลือกชุดฐาน 1.3.0 ที่เก็บช่วงเริ่มงานจากเครื่องเดียวกัน

## งานศิลป์และการทดสอบ

1. **ตัวอย่าง** ใช้ Blender Lab MCP ของโปรเจกต์หลังได้รับอนุมัติ Python เริ่มจาก DOCK 07 ถุงมือ V02, S01 ลังไม้และตู้สินค้า [ตรวจในเกม](../Saved/DockChecks/20261217-190805-139) แล้วขยายเป็น V02, W01, T01, P01, S01 และ N01 [ตรวจหกตระกูล](../Saved/DockChecks/20261217-191512-515) ก่อนทำชุดเต็ม เก็บ [ต้นฉบับและวิธีสร้าง](../ArtSource/Dawn/README_TH.md) และ [ทะเบียนทรัพยากร](ASSET_REGISTER.csv) แยกจาก 1.3.0
2. **DOCK 07** เกลาส่วนคอ ชุด สายรัด ถุงมือ และกระบังสีชา ใช้แผนที่ผิว 2K ร่วมกับอุปกรณ์ [หน้า](../Saved/DawnFinal/Front.png) · [ข้าง](../Saved/DawnFinal/Side.png) · [หลัง](../Saved/DawnFinal/Back.png) · [รายละเอียด](../Saved/DawnFinal/Detail.png) เป็นภาพจาก Blender ส่วน [ล็อบบี้](../Saved/DockChecks/20261217-192356-332/Dock1920/Saved/Screenshots/Windows/Lobby.png) และ [มุมใกล้เพื่อน](../Saved/DuelNetwork/20261217-192639/Host/Saved/Screenshots/Windows/HostKit3.png) มาจากเกม [บันทึกนำเข้า](../Saved/DawnQA/DawnImport1.log) มีคำเตือน FBX 3 รายการเกี่ยวกับเมทริกซ์และการสร้าง bind pose ใหม่ Unreal รายงานว่าสร้างสำเร็จ ใช้โครงเดิม ตรวจ [มุมข้าง](../Saved/DawnMotion/20261217-192526-810/Motion.log) กับ [มุมเรา](../Saved/DawnMotion/20261217-192621-328/Motion.log) พบครบเดิน วิ่ง กระโดด ย่อ เดินข้าง ถอย และสลับช่อง ตำแหน่ง Z สะโพกยืน 93.1 ย่อ 44.0 กลับมายืน 93.0 ซม. ขณะย่อข้อเท้าซ้ายและขวาอยู่ที่ 7.7 และ 7.6 ซม. ในพิกัดเมช ยังไม่ได้วัดการไถลของฝ่าเท้าทุกเฟรม
3. **อุปกรณ์** [ร้านหมุนครบ 24 รหัส](../Saved/DockChecks/20261217-192540-357/Gallery.log) · [ภาพรวมสินค้า](../Saved/DawnQA/Products.jpg) คงราคา ค่าสถานะ ช่องหลักและรอง ลดความสว่างแถบสี แยกผิวเคลือบ ยาง และขอบสึก ตรวจรหัสเมชทั้งสองมุมใน Multiplayer
4. **โกดัง** [นำเข้า 24 + 22 โมเดล](../Saved/DawnQA/FullStaging.log) ฉาก DawnWarehouse01 และ DawnDuelMenu มีส่วนแสดงผล 196 ชิ้น รูปทรงชน 60 ชิ้นและจุดเกิด 4 จุดต่อฉาก คงเป้าซ้อม 4 จุด ตรวจแสงหน้าต่าง ป้าย A/B รอยล้อและพื้นข้างลัง [ก่อน](../Saved/DuelNetwork/20261215-232613/Guest/Saved/Screenshots/Windows/GuestDuel.png) · [หลัง](../Saved/DuelNetwork/20261217-192639/Guest/Saved/Screenshots/Windows/GuestDuel.png) ไม่พบสี่เหลี่ยมดำซ้ำในเฟรมที่ตรวจ [เส้นทาง](../Saved/DockChecks/20261217-192821-773/Route.log) และ [ภาพ 11 มุม](../Saved/DawnQA/Route.jpg) ทดสอบจุดเกิด A/B ฝั่งละสองจุดและเดินด้วยระบบชนจริงตามช่วงทางลาด กลางสนาม และชิดลัง โดยตั้งตำแหน่งใหม่ระหว่างช่วง ความสูงสูงสุด 254.1 ซม.

5. **Development** ใช้ [บิลด์](../Saved/DawnQA/Dev140.log) `Development-20261217-192014/Windows` จาก Documents/ProjectFPS-Builds ตรวจแพ็กเกจ 549 ไฟล์ [Editor 4/4](../Saved/DuelTests/f4fe120897584ebe9f6140ebff939990/index.json) ตรวจแค็ตตาล็อก เศรษฐกิจ ท่าเคลื่อนไหว และ IPv4 ชุดทดสอบเส้นทางเพิ่มภายหลังเฉพาะ Development ใช้เนื้อหา cooked เดียวกันกับไฟล์โปรแกรมที่คอมไพล์ใหม่ใน `DawnRoute140/Windows` ดู [ผล Editor รอบเส้นทาง](../Saved/DuelTests/4d18dd4c53ea4135895ba4680fca7473/index.json) และ [บิลด์เกม](../Saved/DawnQA/GameRoute.log)

### ร้านและเซฟ

ทดสอบ [720p](../Saved/DockChecks/20261217-192356-332/UI1280.log) และ [1080p](../Saved/DockChecks/20261217-192356-332/UI1920.log) ขนาดละ 17 ภาพ รวมซื้อ ยืนยัน สวมใส่ เปิดหน้าสกิน กลับสนาม และ [เปิดใหม่](../Saved/DockChecks/20261217-192356-332/Reload.log) ตรวจ [สำเนาเซฟทดสอบ 1.3.0](../Saved/DockChecks/20261217-192356-332/OldSave.log) ยังมี 100 GP และสวม V02 เหมือนเดิม ทำไฟล์หลักในโปรไฟล์จำลองเสียแล้ว [อ่านจากสำรองได้](../Saved/DockChecks/20261217-192356-332/Recovery.log) ไม่ใช้เซฟของผู้เล่น

### Multiplayer บนเครื่องเดียว

[โฮสต์](../Saved/DuelNetwork/20261217-192639/Host.log) และ [เพื่อน](../Saved/DuelNetwork/20261217-192639/Guest.log) ผ่าน 127.0.0.1 ด้วยสองโปรเซส Development จำกัด 45 FPS ต่อโปรเซส ผลฝั่งโฮสต์ 10–0, 0–10, 0–0 รีแมตช์ทั้งสองครั้ง ตรวจคะแนน สองช่อง เกิดใหม่ที่ 100 HP หลัง 3.01 และ 3.00 วินาที ตรวจรางวัลทั้งสองฝั่ง เพื่อนกลับเมนูและโฮสต์กลับซ้อม ดู [ภาพโฮสต์](../Saved/DawnQA/HostModels.jpg) และ [ภาพเพื่อน](../Saved/DawnQA/GuestModels.jpg) ฝั่งละ 24 ภาพ

ใช้เหตุการณ์ทดสอบอัตโนมัติและย่นเวลากรณีเสมอ รอบปกติคงกติกา 10 แต้ม หรือ 5 นาที เกิดใหม่ 3 วินาที ยังไม่ได้ยืนยันกับคนเล่นจริงสองคน การหลุดกะทันหัน เครื่องใหม่ที่ไม่มี Unreal หรือ Tailscale คนละบ้าน

**ตรวจซ้ำอีก 3 แมตช์** ภาพ GuestKit1 ในรอบแรกบันทึกก่อนกล้องหันเข้าหาคู่แข่ง จึงปรับเฉพาะการทดสอบ Development ให้รอตำแหน่งและทิศกล้องนิ่งก่อนจับภาพ [คอมไพล์ใหม่](../Saved/DawnQA/GameRange.log) ใช้ข้อมูลเกมชุดเดิมกับโปรแกรมทดสอบใน `DawnRange140/Windows` ผล [โฮสต์](../Saved/DuelNetwork/20261217-194142/Host.log) และ [เพื่อน](../Saved/DuelNetwork/20261217-194142/Guest.log) ผ่านครบ 3 รอบเช่นเดิม รวม 6 รอบอัตโนมัติ ตรวจสกินที่ซื้อก่อนรีแมตช์และเป้าซ้อมหลังเพื่อนออก เก็บภาพ 15, 2.6 และ 7.5 เมตร เรียงจากซ้ายไปขวา [โฮสต์](../Saved/DawnQA/HostRange.jpg) · [เพื่อน](../Saved/DawnQA/GuestRange.jpg) และตรวจอุปกรณ์ 24 ภาพต่อฝั่ง [โฮสต์](../Saved/DawnQA/HostFinal.jpg) · [เพื่อน](../Saved/DawnQA/GuestFinal.jpg) ภาพชุดหลังนี้เป็นการตรวจเสริม หน้าเปรียบเทียบยังใช้ชุดแรกเพื่อคงมุมเดียวกับภาพ 1.3.0

### ประสิทธิภาพ

[ผลทั้งหกรอบ](../Saved/DawnQA/Bench140.log) Windows 11, Ryzen 5 8400F และ RTX 5060 ใช้ Windows Development เล่นคนเดียวในสนามซ้อม ShiftWarehouse01 และ DawnWarehouse01 ตามลำดับ DX11 offscreen 1920×1080 Medium ปิด VSync ไม่จำกัด FPS รอ 8 วินาทีหลังสั่งเข้าเกมก่อนหมุนกล้อง 360° ใน 20 วินาที สลับรุ่นทีละรอบ ช่องตัวเลขเป็น FPS / เวลาเฟรม p95 หน่วย ms

| รุ่น | รอบ 1 | รอบ 2 | รอบ 3 | มัธยฐานแยกตามตัวชี้วัด |
| --- | --- | --- | --- | --- |
| 1.3.0 | [242.33 / 5.38](../Saved/DockChecks/20261217-193125-325/Perf.log) | [225.32 / 6.15](../Saved/DockChecks/20261217-193237-659/Perf.log) | [234.88 / 5.74](../Saved/DockChecks/20261217-193346-286/Perf.log) | 234.88 / 5.74 |
| 1.4.0 | [192.09 / 7.31](../Saved/DockChecks/20261217-193202-470/Perf.log) | [227.06 / 5.51](../Saved/DockChecks/20261217-193312-356/Perf.log) | [240.91 / 5.53](../Saved/DockChecks/20261217-193420-183/Perf.log) | 227.06 / 5.53 |

FPS ค่ากลางลดลง 3.33% ส่วน p95 ลดลง 0.21 ms ทุกครั้งผ่าน 60 FPS และ p95 ไม่เกิน 16.67 ms ค่าที่วัดแต่ละรอบแกว่ง มีการตรวจเอกสารและไฟล์ภาพในเครื่องระหว่างวัด จึงไม่สรุปว่า p95 ดีขึ้นอย่างมีนัยสำคัญ ตัวเลขไม่รวมช่วงเริ่มโหลด และใช้แทนผลแบบสองคนหรือ Shipping บนเครื่องอื่นไม่ได้

## ชุด Windows Shipping ที่ตรวจแล้ว

โฟลเดอร์ `%USERPROFILE%\Documents\ProjectFPS-Builds\Shipping-20261217-194313` มี Windows/MyProject.exe และ ProjectFPS-v1.4.0-Windows.zip ขนาด 389,132,713 ไบต์ [คู่มือภาษาไทย](README_TH.md) แนบในเกมทั้งสองแบบ โฟลเดอร์ Review ข้าง ZIP เก็บภาพ คลิป และสรุปผล ชุด 1.3.0 ยังอยู่แยกตามเดิม

```text
SHA-256  7684F89A696BA084E20AA636F56FEF6F9AA106FC3AD3185945D4E837C7D88FD7
```

- [ผล Editor ก่อนแพ็ก](../Saved/DuelTests/c2a69df9e66144fa8110167b6d4cac3e/index.json) ผ่าน 4/4 [บันทึกบิลด์](../Saved/DawnQA/Ship140NoPCH.log) ขั้น Cook ได้ 0 errors และ 0 warnings ตรวจ ZIP ตรงกับเกม 35 ไฟล์ด้วย SHA-256 และตรวจซ้ำหลังแตกลง Verify-20261217-194728 ใช้ Test-WarehouseArchive.ps1
- เปิด MyProject.exe ที่แตกจาก ZIP ด้วยโปรไฟล์ทดสอบแยก DX11 1280×720 ปิดเสียง [หน้าต่างตอบสนอง](../Saved/ShipDawn-20261217-194728/launch.txt) และเห็น [ล็อบบี้ Shipping](../Saved/ShipDawn-20261217-194728/Lobby.png) แสดงภาษาไทยและ v 1.4.0 ปิดหน้าต่างได้ บันทึกรอบนี้ไม่มีรหัสออกของโปรเซสลูก จึงยืนยันเฉพาะหน้าต่างและภาพที่จับได้
- [ภาพพรีวิวแยก](../Saved/WarehousePreview/Saved/Screenshots/WindowsEditor/HighresScreenshot00002.png) ได้จาก Preview-Warehouse.ps1 -Capture ใช้ตรวจฉากเท่านั้น การตรวจเวลาเฟรมและ Multiplayer ใช้ Development
- [ความพยายามแรก](../Saved/DawnQA/Ship140.log) ติด C1085 พื้นที่สำหรับ PCH ไม่พอ เก็บไฟล์ชั่วคราวที่เขียนไม่สมบูรณ์ไว้ที่ Documents/ProjectFPS-Builds/Dawn140-C1085-20261217-193759.pch นอกชุดส่งมอบ [บีบอัดด้วย NTFS](../Saved/DawnQA/Compression140.txt) เฉพาะโปรแกรมทดสอบเดิม DawnA ถึง DawnG แฮชตรงกันก่อนและหลัง แล้วใช้ -NoPCH จนบิลด์ผ่าน

## ทำซ้ำใน PowerShell

รันจากรากโปรเจกต์โดยปิด Editor ใช้โฟลเดอร์ Windows จากบิลด์ Development ที่ตรงกับโค้ดนี้ ตัวอย่างอ้างถึงชุดฐานและเซฟทดสอบในเครื่อง เปลี่ยนเส้นทางให้ตรงกับเครื่องที่ใช้

```powershell
$root = "$env:USERPROFILE\Documents\ProjectFPS-Builds"
.\Scripts\Build-Warehouse.ps1 -Target Check
.\Scripts\Build-Warehouse.ps1 -Target Development -OutputRoot $root
$game = Join-Path (Get-ChildItem $root -Directory -Filter 'Development-*' | Sort-Object Name -Descending | Select-Object -First 1).FullName 'Windows'
.\Scripts\Test-Dock.ps1 -GameDir $game -PreviousTestSave 'Saved/DockChecks/20261215-232418-262/Dock1920/Saved/SaveGames/DockProfile.sav'
.\Scripts\Test-Dock.ps1 -GameDir $game -Gallery
.\Scripts\Test-Dock.ps1 -GameDir $game -Route
foreach ($observer in $true,$false) {
    $frames = .\Scripts\Test-DawnMotion.ps1 -GameDir $game -Observer:$observer
    powershell.exe -NoProfile -File .\Scripts\Export-DawnClip.ps1 -Frames "$frames"
}
.\Scripts\Test-Multiplayer.ps1 -GameDir $game
foreach ($i in 1..3) {
    foreach ($dir in "$root\Development-20261215-225150\Windows",$game) {
        .\Scripts\Test-Dock.ps1 -GameDir $dir -Benchmark
    }
}
node Scripts/Compare-Dawn.mjs Saved/DockChecks/20261215-232418-262 Saved/DockChecks/20261217-192356-332 Saved/DuelNetwork/20261215-232613 Saved/DuelNetwork/20261217-192639 --expanded --final
.\Scripts\Build-Warehouse.ps1 -Target Shipping -NoPCH -OutputRoot $root
```

คำสั่งสร้าง HTML ใช้รหัสรอบของชุดเปรียบเทียบนี้ เปลี่ยนรหัสตามผลรอบใหม่และเก็บ HTML ก่อนหน้าก่อนรันซ้ำ สคริปต์บิลด์ตรวจ ZIP กับโฟลเดอร์ Windows อัตโนมัติ

## ประวัติชุดทดลองก่อนนำเข้าโมเดลใหม่

DawnD ถึง DawnG เป็นการทดลองกับเมช 1.3.0 ป้ายรุ่นในชุดเหล่านี้ยังเป็น 1.3.0 ผลยืนยันของชุด 1.4.0 อยู่ด้านบน

## ท่าย่อและกระโดดใน DawnG

[คลิปมุมผู้สังเกตการณ์](../Saved/DawnQA/Warehouse-Duel-Observer-DawnG.mp4) จาก [เกม Windows Development](../Saved/DawnQA/DawnG/Windows) ใช้ฉากและโมเดลชุดเดียวกับ DawnF และ [บิลด์ C++ ใหม่](../Saved/DawnQA/GamePose.log) ตรวจ 180 เฟรม 1280×720 ด้วยเวลาจำลอง 30 Hz เปิดอ่านคลิปยาว 6 วินาทีและตรวจเฟรมจากไฟล์ MP4 ที่ 0.1, 1.9, 3.45 และ 5.25 วินาที คลิปไม่มีเสียง

ปรับท่าตัวเต็มใน Unreal โดยใช้การคำนวณงอขาทั้งสองข้างจากตำแหน่งปลายเท้า (Two Bone IK) ร่วมกับท่าเดินเดิม คงค่าการเคลื่อนที่ การชน และการส่งสถานะผู้เล่นเดิม เปรียบเทียบเฟรม 157 [ก่อน](../Saved/DawnMotion/20261216-003407-053/Profile/Saved/Screenshots/Windows/Dawn157.png) กับ [หลัง](../Saved/DawnMotion/20261216-004534-408/Profile/Saved/Screenshots/Windows/Dawn157.png) ในจังหวะกดปุ่มเดียวกัน กล้องผู้สังเกตการณ์เลื่อนจุดมองขึ้น 20 ซม. ระหว่างย่อเพื่อเก็บหมวกในภาพ จึงเทียบการเปลี่ยนท่าด้วย [ค่ากระดูกที่บันทึกในเกม](../Saved/DawnMotion/20261216-004534-408/Motion.log) ด้วย

| เฟรม | สะโพก | เท้าซ้าย | เท้าขวา |
| --- | ---: | ---: | ---: |
| [8 ยืน](../Saved/DawnMotion/20261216-004534-408/Profile/Saved/Screenshots/Windows/Dawn008.png) | 93.1 | 7.5 | 7.5 |
| [60 กระโดด](../Saved/DawnMotion/20261216-004534-408/Profile/Saved/Screenshots/Windows/Dawn060.png) | 91.8 | 33.7 | 56.5 |
| [157 ย่อ](../Saved/DawnMotion/20261216-004534-408/Profile/Saved/Screenshots/Windows/Dawn157.png) | 44.0 | 7.7 | 7.6 |
| [177 กลับมายืน](../Saved/DawnMotion/20261216-004534-408/Profile/Saved/Screenshots/Windows/Dawn177.png) | 93.0 | 7.7 | 7.6 |

วัดแกน Z ของกระดูกในพิกัดของเมช หน่วยเซนติเมตร ระยะจากพื้นถึงพื้นรองเท้าและการเคลื่อนเท้าระหว่างเดินย่อต้องตรวจอีกครั้งเมื่อได้โมเดลใหม่

- [ผล Editor](../Saved/DuelTests/68974463915a40c0b6279b0a4e1e9b04/index.json) ผ่าน 4 จาก 4 ไม่มีคำเตือนในผลทดสอบ
- [ภาพตัวอย่างโกดัง](../Saved/DawnWarehousePreview/Saved/Screenshots/WindowsEditor/HighresScreenshot00000.png) ใช้ `Preview-Warehouse.ps1 -Dawn -Capture` ตรวจแสงและการโหลดวัสดุจาก Saved/Dawn14 แยกจากเกมหลัก
- [กล้องผู้เล่น](../Saved/DawnMotion/20261216-004815-842/Motion.log) บันทึก 180 เฟรมแยกจากกล้องผู้สังเกตการณ์ ตรวจ [ช่องรอง](../Saved/DawnMotion/20261216-004815-842/Profile/Saved/Screenshots/Windows/Dawn083.png) และ [ย่อหลังกลับช่องหลัก](../Saved/DawnMotion/20261216-004815-842/Profile/Saved/Screenshots/Windows/Dawn157.png)
- [Host](../Saved/DuelNetwork/20261216-004646/Host.log) และ [Guest](../Saved/DuelNetwork/20261216-004646/Guest.log) ผ่าน Test-Multiplayer.ps1 ในเครื่องเดียว 3 รอบ โฮสต์ชนะ 10–0 แพ้ 0–10 และเสมอ 0–0 ครบทั้งสองช่อง 24 รหัส เกิดใหม่ รางวัล รีแมตช์ และออกจากห้อง รอบเสมอย่นเวลา การวัดกระดูกด้านบนมาจากโหมดซ้อม ทดสอบข้ามบ้านและการมองเพื่อนเดินย่อจริงยังค้างอยู่

## การเคลื่อนไหวและการยึดอุปกรณ์ใน DawnF

ทดสอบด้วย [Windows Development](../Saved/DawnQA/DawnF/Windows) ที่ใช้เนื้อหาจาก [DawnE](../Saved/DawnQA/DawnE.log) รวมกับ [ไฟล์เกมที่บิลด์ใหม่](../Saved/DawnQA/GameWrist.log) หลังแก้เฉพาะ C++ ยังใช้โครงร่างและเมชของ 1.3.0 ส่วนภาพเปรียบเทียบ 14 คู่ด้านล่างเป็นของ DawnD

- [Editor](../Saved/DawnQA/EditorWrist.log) และ [ผลอัตโนมัติ](../Saved/DuelTests/548d4e2204d543cb8db565b027de2983/index.json) ผ่าน 4 จาก 4 รวมการตรวจท่ายืนและท่าเดินกับวิ่งอย่างละ 8 ทิศบนโครงกระดูกเดียวกัน
- [คลิปมุมผู้สังเกตการณ์](../Saved/DawnQA/Warehouse-Duel-Observer-DawnF.mp4) 6 วินาที 720p ที่ 30 เฟรมต่อวินาที ไม่มีเสียง [บันทึก](../Saved/DawnMotion/20261216-003407-053/Motion.log) ตรวจครบ 7 สถานะและทิศทางหน้า หลัง ซ้าย ขวา กล้องทดสอบซ่อนเป้าซ้อมเพื่อให้เห็นตัวละครเต็มตัว
- อุปกรณ์เคยลอยเมื่อเปลี่ยนท่าเพราะยึดกับแคปซูลตัวละคร เปลี่ยนให้ตามข้อมือขวาโดยอิงตำแหน่งท่ายืนเดิม เทียบเฟรม 22 [ก่อนแก้](../Saved/DawnMotion/20261216-002912-822/Profile/Saved/Screenshots/Windows/Dawn022.png) และ [หลังแก้](../Saved/DawnMotion/20261216-003407-053/Profile/Saved/Screenshots/Windows/Dawn022.png)
- [Host](../Saved/DuelNetwork/20261216-003510/Host.log) และ [Guest](../Saved/DuelNetwork/20261216-003510/Guest.log) ผ่านจุดตรวจในบันทึกครบ 3 รอบที่ 127.0.0.1 ผลฝั่งโฮสต์ 10–0, 0–10, 0–0 ตรวจตำแหน่งยึดกับกระดูกมือครบ 24 รหัส สองช่อง คะแนน รางวัล เกิดใหม่ รีแมตช์ กลับซ้อมและกลับเมนู ใช้เหตุการณ์จำลองและเร่งจบรอบเสมอ
- [ร้านและเซฟ](../Saved/DockChecks/20261216-003909-458) ผ่านทั้ง 720p และ 1080p ทดสอบซื้อ สวมใส่ ซ้อม โหลดซ้ำ เปิดสำเนาเซฟทดสอบ 1.3.0 และกู้จากสำรองเมื่อไฟล์จำลองเสีย
- **ปัญหาใน DawnF ซึ่งแก้ใน DawnG** [เฟรมย่อ](../Saved/DawnMotion/20261216-003407-053/Profile/Saved/Screenshots/Windows/Dawn150.png) รับคำสั่งย่อได้ แต่ขายังอยู่ในท่ายืนและกล้องทดสอบตัดส่วนบนของหมวก ช่วงลอยตัวใช้การชะลอท่าเดิม ต้องตรวจท่าย่อและกระโดดอีกครั้งกับเมชใหม่

เตรียมการส่ง UV และแนวผิวรายมุมเข้า Unreal ในสำเนาแยก ทดสอบข้อมูลจำลองแล้ว ยังไม่ได้ผ่านขั้นนำเข้าจาก Blender ของรุ่นนี้ ตรวจเครื่องมือ Test-WarehouseArchive.ps1 ด้วย ZIP 1.3.0 เดิมแล้วตรงกัน 35 ไฟล์ และตรวจพบการแก้ข้อมูลขนาดเท่าเดิมในชุดทดสอบจำลอง

## สิ่งที่ดูได้ในเครื่องจาก DawnD

- [ภาพก่อนและหลัง 14 คู่](../Saved/DawnQA/Warehouse-Duel-Dawn.html) ใช้ภาพจาก Windows Development ผ่าน DX11 รวมมุมโฮสต์ เพื่อน ร้าน 6 ตระกูล และสนามที่ 720p กับ 1080p
- [คลิปซ้อม 6 วินาที](../Saved/DawnQA/Warehouse-Duel-DawnD.mp4) จากเกมจริงที่ 1280×720 ไม่มีเสียง ใช้ 180 เฟรมตามเวลาจำลองคงที่ 30 Hz และโปรไฟล์แยก เปิดอ่าน MP4 กลับแล้ว ตรวจภาพที่ 0.1, 1.9, 3.45 และ 5.25 วินาที ใช้ดูการเคลื่อนไหวเท่านั้น
- [เกม Development แยก](../Saved/DawnQA/DawnD/Windows) สร้างใน Saved/Dawn14 จากไฟล์เกมที่บิลด์ใหม่พร้อมชุดทดสอบ ภาพต้นฉบับอยู่ใน Saved ทั้งหมด

## หลักฐานของรอบ DawnD

| งาน | ผล |
| --- | --- |
| Editor | [ผลอัตโนมัติ](../Saved/DuelTests/10dda2fbfdb74470887d6fc9807181ad/index.json) ผ่าน 3 จาก 3 ไม่มีคำเตือนในผลทดสอบ |
| วัสดุ | ปรับผิวของ 24 รหัสและชิ้นส่วนฉาก 22 แบบในสำเนาทดลอง พร้อมวัสดุชุดและถุงมือ รวมวัสดุที่สร้าง 16 รายการใน /Game/Dawn/Rafb0de7797 |
| บิลด์ | [เกม](../Saved/DawnQA/GameMotion.log) และ [แพ็ก DawnD](../Saved/DawnQA/DawnD.log) สำเร็จ ขั้น cook รายงาน 0 errors และ 0 warnings |
| ตรวจการเคลื่อนไหว | [Motion.log](../Saved/DawnMotion/20261216-001407-819/Motion.log) ตรวจการเดิน วิ่ง กระโดด ย่อ เดินข้าง ถอย สลับช่องครบ 7 สถานะ ใช้ Enhanced Input และสลับผ่านฟังก์ชันเกมโดยตรง |
| Multiplayer | [Host](../Saved/DuelNetwork/20261216-001518/Host.log) และ [Guest](../Saved/DuelNetwork/20261216-001518/Guest.log) ผ่าน 3 รอบบน 127.0.0.1 ผลโฮสต์ 10–0, 0–10, 0–0 ตรวจเกิดใหม่ สองช่อง โมเดลทั้ง 24 รหัสสองมุม รางวัล รีแมตช์ ออกและกลับซ้อม ใช้เหตุการณ์จำลองและย่นเวลารอบเสมอ |
| ร้านและเซฟ | [ผลทดสอบ](../Saved/DockChecks/20261216-001733-592) เก็บภาพ 17 ภาพต่อขนาด ตรวจร้าน คลัง สำเนาเซฟทดสอบ 1.3.0 และกู้เซฟจากสำรอง |

## ข้อค้นพบ

- ขยายขอบเขตแสดงผลของแผ่นพื้น 77 ชิ้นเป็น 1.6 เท่า โดยคงตำแหน่งและการชนเดิม ตรวจจังหวะสลับช่องที่เคยเห็นพื้นดำ [ก่อน](../Saved/DuelNetwork/20261215-232613/Guest/Saved/Screenshots/Windows/GuestDuel.png) และหลังทั้ง [โฮสต์](../Saved/DuelNetwork/20261216-001518/Host/Saved/Screenshots/Windows/HostDuel.png) กับ [เพื่อน](../Saved/DuelNetwork/20261216-001518/Guest/Saved/Screenshots/Windows/GuestDuel.png) ไม่พบสี่เหลี่ยมดำในเฟรมที่ตรวจ
- DawnC แพ็กสำเร็จแต่มีปัญหาวัสดุ 8 รายการใน [บันทึก](../Saved/DawnQA/DawnC.log) เพราะอ่านช่อง alpha จาก RGB ของ vertex color แก้ด้วยการต่อขา A โดยตรงให้โคมและหน้าต่าง เพิ่มการตรวจข้อผิดพลาดนี้ในบิลด์และการทดสอบทั้งสองชุดแล้ว ไม่พบซ้ำใน DawnD
