# Warehouse Duel · SHIFT

งานศิลป์ของ ProjectFPS สำหรับ Warehouse Duel 1.3.0 สร้างขึ้นใหม่ในโปรเจกต์ ใช้แผนที่ Warehouse01 เดิมเป็นต้นทางของจุดเกิด แสง และพื้นที่ชน

- Shift-Arena.glb มีชิ้นส่วน 22 แบบ จัดวาง 200 ตำแหน่ง รวมเป้าซ้อม 4 จุด
- Shift-Catalog.glb มีไอเทม 24 แบบ เรียงแถว V W T P S N จากบนลงล่าง แต่ละแถวเรียงรหัส 01 ถึง 04 จากซ้ายไปขวา
- OBJ แต่ละชิ้นใช้ Shift.mtl ร่วมกัน พิกัดเป็นเซนติเมตร แกน Z ขึ้น ส่วน GLB ใช้เมตร แกน Y ขึ้น
- Hall.png และ West.png เป็นภาพตัวอย่างจากข้อมูลเมชพร้อมไอเทมจำลองที่กล้อง แสงและตำแหน่งมือยังต้องตรวจในเกม
- Items.png และ Angles.png แสดงรูปร่างของไอเทม ภาพ Port.png แสดงชิ้นส่วนฉากหลัก

## สร้างไฟล์อีกครั้ง

จากรากโปรเจกต์ใช้ Node.js 24 รัน `node ArtSource/Shift/Export.mjs` ผลลัพธ์อยู่ใน `Saved/Shift` สคริปต์ตรวจขอบของแต่ละชิ้น ทิศทางหน้า จำนวนไอเทม ขนาดตามแนวยาว และดัชนีของ GLB ที่อ่านกลับมา ขอบปิดของแต่ละส่วนไม่ได้รับประกันว่าชิ้นส่วนย่อยทุกชิ้นเชื่อมเป็นผิวเดียวกัน

## การนำเข้า

ใช้ Blender Lab MCP หลังผู้ใช้อนุมัติงาน Python สำหรับ SHIFT เท่านั้น เริ่มจากเซสชันใหม่ตาม Docs/BLENDER_TH.md และเลือกงาน `--make-shift` ใน Scripts/Test-BlenderMCP.mjs เพื่อประกอบสองฉากแยกในไฟล์ .blend ใต้ Saved/Shift

ไฟล์ Shift.blend ในโฟลเดอร์นี้เป็นต้นฉบับที่ตรวจแล้ว Scripts/Make-Shift.py เขียนข้อมูลสามเหลี่ยมจาก Blender ลง Saved/Shift/BlenderMeshes.json ระหว่างสร้างไฟล์ โดยแปลงเมตรเป็นเซนติเมตรและกลับแกน Y เพียงครั้งเดียว

บนเครื่องพัฒนา ให้ใช้ UnrealEditor-Cmd ของ UE 5.9 กับ MyProject.uproject และตัวเลือก `-run=pythonscript -EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities,GeometryScripting -unattended -nop4 -nosound -nullrhi` พร้อม `-script=เส้นทางเต็มของสคริปต์` ตามลำดับนี้

1. Scripts/Import-Shift.py สร้างเมชและวัสดุที่ยังไม่มีใน Content/Shift แล้วเติม DA_Shift จากข้อมูลใน DA_Dock หากต้องการเปลี่ยนรูปทรงที่มีอยู่ ให้สร้างแพ็กเกจใหม่ก่อนสลับอ้างอิง การรันซ้ำใช้เมชที่มีอยู่
2. Scripts/Map-Shift.py สร้าง ShiftWarehouse01 และ ShiftDuelMenu ใหม่จาก Warehouse01 ให้เก็บงานที่ปรับด้วยมือในสองแผนที่ปลายทางก่อนรันซ้ำ สคริปต์คงวัตถุชน 60 ชิ้นและเพิ่มวัตถุแสดงผล 196 ชิ้น เกมสร้างเป้าซ้อมอีก 4 ชิ้นตอนเล่น
3. ทดสอบผ่าน Build-Warehouse.ps1, Test-Dock.ps1 และ Test-Multiplayer.ps1 ตาม README หลัก ตรวจสีสกิน แนวมือ ระยะจากกล้อง จุดเกิดทั้งสองฝั่งและการซ่อนเป้าเมื่อเพื่อนเข้าห้อง
