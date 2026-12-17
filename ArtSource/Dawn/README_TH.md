# SHIFT กะเช้า · ไฟล์ต้นฉบับ 1.4.0

เปิด Dock07.blend เพื่อแก้ตัวละครและถุงมือ หรือ Study.blend เพื่อดูชิ้นส่วน 46 แบบในฉาก Dawn Detail Study ไฟล์นี้วางโมเดลแยกกันเพื่อดูรูปทรง ตำแหน่งในเกมอยู่ในแผนที่ DawnWarehouse01 และ DawnDuelMenu ไฟล์ FBX ทั้งสองใช้จุดหมุนเดิมของ 1.3.0 และโครงกระดูก UE เดิม แผนที่ T_Dawn_Grain_N.tga เป็นผิวนูนร่วมของชุดและอุปกรณ์ วัสดุสีและความหยาบสร้างใน Unreal

## สร้างซ้ำในพื้นที่ทดลองใหม่

1. ทำตาม [วิธีเปิด Blender Lab](../../Docs/BLENDER_TH.md) และเตรียม Rig.fbx ใน Saved/BlendLab ใช้ไฟล์ต้นทาง ArtSource/Shift/Shift.blend และสร้าง index.json กับ Palette.json จาก `node ArtSource/Shift/Export.mjs` เก็บเวอร์ชันที่มีอยู่ก่อนทำซ้ำ
2. ใช้ Blender MCP เฉพาะโปรเจกต์ในฉากเริ่มต้นใหม่ หลังได้รับอนุมัติ Python ให้เรียก `node Scripts/Test-BlenderMCP.mjs --approve-python --make-dawn-full` เพื่อสร้างไฟล์พร้อม UV และแนวผิวรายมุมใน Saved/DawnFinal คำสั่งนี้ต้องการโฟลเดอร์ผลลัพธ์ใหม่ เปิดดูภาพ Front, Side, Back และ Detail ก่อนนำเข้า
3. ในสำเนา Saved/Dawn14 ที่เตรียมจากฐาน 1.3.0 และผ่าน Dawn-Light.py แล้ว ใช้ UnrealEditor-Cmd เรียก Scripts/Dawn-Final.py ผ่าน PythonScriptPlugin, EditorScriptingUtilities และ GeometryScripting โดยตั้ง Interchange.FeatureFlags.Import.FBX เป็น 0 เฉพาะคำสั่งนำเข้า ต้องมี Saved/Shift/BlenderMeshes.json จากขั้นสร้าง SHIFT เดิม เลือกชื่อแพ็กเกจใหม่เมื่อต้องทำรุ่นถัดไป เก็บแผนที่เดิมและโมเดลเดิมไว้
4. ตรวจการโหลดแพ็กเกจ วัสดุ การขยับ และรูปจากเกมก่อนนำแพ็กเกจที่ตรวจแล้วเข้า Content ดู [ผลทดสอบและข้อจำกัด](../../Docs/QA_V1_4_TH.md)

ผู้เล่นใช้ ZIP และไม่จำเป็นต้องมี Blender, Python, MCP หรือ Unreal Editor
