# Warehouse Duel 1.3.0 · SHIFT

ตรวจบน Windows เมื่อ 15 ธันวาคม 2569 ด้วย Unreal Engine 5.9.0 ไฟล์หลักฐานอยู่ภายในเครื่อง พาธ Saved ด้านล่างเริ่มจากรากโปรเจกต์ ส่วนโฟลเดอร์ชุดเกมเริ่มจาก %USERPROFILE%/Documents/ProjectFPS-Builds

## งานภาพ

- เทียบกับภาพเดิมใน Saved/DockChecks/20261215-201058-275 ทดสอบจาก Blender 5.2.5 LTS แบบพกพาผ่าน Lab MCP เฉพาะ 127.0.0.1 ตรวจฉากจริงและบันทึกใน Saved/BlendLab/ShiftMCP.log ปิดโปรเซสที่ใช้ทำงานหลังบันทึกเรียบร้อย
- ต้นฉบับ ArtSource/Shift/Shift.blend มีฉาก Shift Arena และ Shift Catalog สคริปต์ตรวจจำนวนสามเหลี่ยมและขนาดทั้ง 46 โมเดล ตัวอย่างภาพ V03 จาก Blender อยู่ที่ Saved/Shift/BlenderSide.png, BlenderFront.png, BlenderRear.png และ BlenderDetail.png
- Saved/Import-Shift.log และ Saved/Map-Shift.log เป็นผลนำเข้า Unreal รอบสำเร็จ ใช้โมเดล 24 แบบจากแค็ตตาล็อกใหม่กับฉาก 22 แบบ ใช้รูปทรงชนเดิม 60 ชิ้นตามขนาดที่กำหนดใน Scripts/Map-Shift.py และเก็บฉากต้นฉบับทั้งสองไว้
- การตรวจชุดแรกพบว่า Unreal รายงานการชนบนชิ้นตกแต่งเดิมด้วย จึงเก็บเฉพาะวัตถุชนหลัก ปิดการชนของงานภาพใหม่ การเคลื่อนที่ชิดขอบวัตถุบางจุดอาจแตกต่างจากรุ่นก่อน ยังไม่ได้เดินตรวจทุกขอบด้วยผู้เล่นจริง

## ผลทดสอบ Development

ใช้ Scripts/Build-Warehouse.ps1 -Target Check จากนั้นรัน -Target Development -NoPCH กับโฟลเดอร์ปลายทางข้างต้น ได้ Development-20261215-225150/Windows ตรวจจาก Saved/V13Development.log

| รายการ | ผล | หลักฐานภายใต้ Saved |
| --- | --- | --- |
| ตรวจแพ็กเกจ | 458 ไฟล์ผ่านการตรวจส่วนหัว | Build-Warehouse.ps1 -Target Check |
| Editor | HostAddress, Catalog, Economy ผ่าน 3/3 ไม่มีคำเตือนในผลทดสอบ | DuelTests/8b91e7b8b6004f21ab74ffda9dbe77c4/index.json |
| Test-Dock.ps1 | ภาพ 34 ไฟล์ที่ 1280×720 และ 1920×1080 ตรวจภาพล็อบบี้ ร้าน อุปกรณ์หลักและรอง และสนามซ้อม | DockChecks/20261215-225707-133 |
| เซฟ | เปิดซ้ำ โหลดสำเนาจากชุดทดสอบ 1.2.0 และจำลองไฟล์หลักเสียในโฟลเดอร์แยก ได้ 100 GP และ V02 ตรงกันทุกครั้ง | Reload.log, OldSave.log และ Recovery.log ในชุดเดียวกัน |
| Test-Multiplayer.ps1 | เกมสองโปรเซสผ่านทั้ง 3 รอบ โฮสต์ชนะ 10–0 ผู้เข้าร่วมชนะ 10–0 และเสมอ 0–0 | DuelNetwork/20261215-225834/Host.log และ Guest.log |
| Test-Dock.ps1 -Benchmark | เฉลี่ย 223.28 FPS เวลาเฟรม p95 6.84 ms จาก 4,466 ตัวอย่าง | DockChecks/20261215-230053-146/Perf.log |

เกมสองโปรเซสใช้ 127.0.0.1 จำกัดฝั่งละ 45 FPS ผ่านเหตุการณ์คะแนนจำลองและย่นเวลารอบเสมอ ตรวจคะแนน การเกิดใหม่ 3.06 วินาที การสลับช่อง การแสดงโมเดล 24 แบบทั้งมุมผู้เล่นและเพื่อน รางวัล รีแมตช์ และกลับสู่สนามซ้อมเมื่อเพื่อนออก ตรวจพบเป้า 4 จุดถูกซ่อนและปิดการชนระหว่างดวลแล้วเปิดกลับเมื่อเล่นคนเดียว ภาพตัวอย่างจาก HostKit3.png และ GuestKit21.png ในโฟลเดอร์ภาพของแต่ละโปรเซส

ผลประสิทธิภาพวัดโหมดซ้อมคนเดียวโดยหมุนกล้อง 20 วินาทีหลังอุ่นเครื่องบน RTX 5060 แบบ DX11 offscreen 1920×1080 Medium ปิด VSync และไม่จำกัด FPS ค่าเฉลี่ยรุ่น 1.2.0 ที่บันทึกก่อนหน้านี้อยู่ที่ 377.04 FPS การทดสอบคนละรอบมีภาระเครื่องต่างกัน จึงยังระบุสาเหตุของความต่างไม่ได้

ยังไม่ได้ทดสอบผู้เล่นจริงข้ามเครื่องผ่าน Tailscale ห้องเต็ม การปิดเกมกะทันหันของโฮสต์ การติดตั้งบนเครื่องเปล่า หรือทุกท่าของตัวละคร ชุด Shipping ไม่มีตัวขับการทดสอบ Development

## ชุด Windows Shipping

- ใช้ Scripts/Build-Warehouse.ps1 -Target Shipping -NoPCH กับปลายทางเดิม ตรวจ Saved/V13Shipping.log และ Saved/DuelTests/de5e4b464bd84136b2bd8b87d9b7f656/index.json ผ่าน 3/3 ขั้น Cook ประมวลผล 665 แพ็กเกจ รายงาน 0 errors และ 0 warnings
- บันทึก Editor มีคำเตือนของปลั๊กอิน Fab, TextureGraph และข้อความแจ้งของ ModelContextProtocol บันทึก Development มีแจ้งเรื่องหน่วยความจำขณะประมวลผลตัวละครและ PerfToolset ไม่มีข้อผิดพลาดของวัสดุ SHIFT ในผล Cook
- เปิด Shipping-20261215-230255/Windows/MyProject.exe ผ่านตัวเปิดหลักด้วยโปรไฟล์ทดสอบแยก ตรวจว่าโปรเซส MyProject-Win64-Shipping.exe มีหน้าต่างและตอบสนองหลังเปิด 20 วินาทีแล้วจึงปิด ดู Saved/ShipShift/launch.txt
- เทียบ SHA256 หลังอ่านกลับจาก ZIP ตรงกับไฟล์ปลายทางทุกไฟล์ 35/35 มีคู่มือไทยและใบอนุญาตฟอนต์ ไม่พบ .blend, .fbx, .py, .sav, config.toml หรือ .pdb ในชุดเกม
- Shipping-20261215-230255/ProjectFPS-v1.3.0-Windows.zip ขนาด 369,369,239 ไบต์ SHA256 `26A477C4A525D38717DEB05747F65D4F6EC5CDDF3F3F549E2C40E24BBA78695D`

## พรีวิวฉาก

Scripts/Preview-Warehouse.ps1 -Capture ผ่าน ตรวจภาพ Saved/WarehousePreview/Saved/Screenshots/WindowsEditor/HighresScreenshot00001.png เห็นตู้สินค้า ลัง แนวทางลาด คาน และป้ายฝั่ง A บันทึก Saved/V13Preview.log แจ้งว่าไม่มี SDK สำหรับบางแพลตฟอร์มนอก Windows ซึ่งไม่ได้ใช้ในชุดนี้
