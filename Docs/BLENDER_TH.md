# Warehouse Duel · สั่งงาน Blender เป็นภาษาไทย

เปิดโฟลเดอร์โปรเจกต์ใน Codex บนเครื่องพัฒนา เลือก $projectfps-blender แล้วพิมพ์โจทย์ เช่น “ทำชุดช่าง DOCK 07 ให้ตะเข็บเห็นชัดขึ้นเมื่อยืนในล็อบบี้” เลือก V1 เมื่อต้องการงานใหม่ หรือ V2 เมื่อมีชิ้นเดิมให้เทียบ

## Master Prompt V1 · สร้างชิ้นใหม่

> รับบทศิลปิน 3D และนักพัฒนา Unreal 5.9 ของ Warehouse Duel โจทย์ของฉันคือ «ใส่ข้อความสั้น ๆ» อ่านโปรเจกต์และดูภาพจากเกมก่อน สรุปข้อกำหนดเป็นรูปร่าง สัดส่วน วัสดุ จุดเด่น และมุมที่ผู้เล่นจะเห็น ระบุชิ้นเดียวที่จะทำให้เสร็จก่อน ใช้สไตล์โกดังอุตสาหกรรมกึ่งสมจริง เหล็กมีรอยใช้ ผ้าด้าน สีส้มเป็นจุดนำสายตา รักษาความชัดของตัวละครทั้งในแสงและเงา
>
> ตรวจการเชื่อมต่อ Blender Lab MCP ด้วยข้อมูลจากฉากจริง ขออนุมัติก่อนรัน Python สร้างต้นฉบับที่แก้ต่อได้ในฉากแยก ทำ UV และวัสดุให้ตรงกับ Unreal ตรวจขนาด แกน จุดหมุน และโครงกระดูกเมื่อเกี่ยวข้อง เก็บสคริปต์ ต้นฉบับ และที่มา เรนเดอร์หน้า ข้าง หลัง และรายละเอียด เปิดดูภาพ แก้ข้อบกพร่อง แล้วนำ FBX เข้าแพ็กเกจใหม่ด้วย Unreal Editor รักษาการควบคุม กติกา เซฟ และเครือข่าย ทดสอบจากเกม Windows จริงและส่งหลักฐานพร้อมไฟล์ที่เปิดเล่นได้ ห้ามเผยแพร่หรือส่งไฟล์ออกไปเอง

## Master Prompt V2 · ปรับจากภาพเดิม

> ปรับ «ชื่อชิ้นและสิ่งที่อยากเปลี่ยน» ใน Warehouse Duel โดยใช้ $projectfps-blender เก็บภาพก่อนแก้จากเกมด้วยมุม แสงและความละเอียดที่ทำซ้ำได้ เลือกปัญหาสำคัญที่สุดจากภาพ เช่น ขอบแตก ผ้าเหมือนพลาสติก ข้อต่อยุบ หรือสีจมหาย เทียบกับเป้าหมายแล้วแก้เฉพาะต้นเหตุ เก็บต้นฉบับรุ่นเดิมไว้ ขออนุมัติก่อนรัน Python และตรวจ MCP ด้วยการอ่านฉากจริง
>
> ปรับต้นฉบับและสคริปต์ให้ตรงกัน ตรวจภาพหลายมุม นำเข้า Unreal แล้วเทียบภาพเดิมกับภาพใหม่ในเกม ทดสอบทั้งตอนนิ่งและเคลื่อนไหว ตรวจการแสดงผลฝั่งเราและเพื่อนหลังเกิดใหม่ ตรวจเฟรมที่ 1080p Medium และทดสอบเซฟเดิมด้วยสำเนาแยก สรุปสิ่งที่เห็นจริงและสิ่งที่ยังไม่ได้ทดสอบ ระบุโฟลเดอร์หลักฐานและชุด Windows ให้ชัดเจน

## ตั้งค่าเครื่องพัฒนา

เปิด PowerShell ที่รากโปรเจกต์ ใช้ Windows x64, uv, Python 3.12 และ Node.js สำหรับทดสอบ MCP ในเครื่อง ติดตั้งใหม่เมื่อย้ายเครื่องหรือเมื่อโฟลเดอร์ Saved ถูกล้าง

~~~powershell
.\Scripts\Setup-DockBlender.ps1
codex.cmd mcp get dock_blender
~~~

ตัวติดตั้งตรวจ SHA256 ก่อนแตกไฟล์ [Blender 5.2.5 Portable](https://www.blender.org/releases/5-2/) และ [Blender Lab MCP 1.0.3](https://projects.blender.org/lab/blender_mcp/releases/tag/v1.0.3) ลงใน Saved/BlendLab และสร้างไฟล์ .codex/config.toml เฉพาะโปรเจกต์ หากมีค่าเดิมที่ต่างกัน ตัวติดตั้งจะแสดงเฉพาะส่วนที่ต้องเพิ่มโดยรักษาไฟล์เดิมไว้ โหลดโปรเจกต์ที่เชื่อถืออีกครั้งใน Codex แล้วตรวจชื่อ dock_blender ใน /mcp

## เปิดเฉพาะตอนใช้งาน

ตัวเชื่อมรัน Python ด้วยสิทธิ์ของผู้ใช้ Windows โปรไฟล์พกพาแยกการตั้งค่าแต่ยังเข้าถึงข้อมูลของบัญชีได้ เปิดเฉพาะเวลาที่ต้องใช้และตรวจโค้ดก่อนอนุมัติ สคริปต์ใช้โหมดออนไลน์สำหรับโปรเซสนี้เพื่อให้ส่วนเสริมเปิดช่องรับคำสั่งที่ 127.0.0.1 พอร์ต 9876 ไม่ต้องแก้ Firewall หรือ Tailscale ห้ามเปิดให้เครื่องอื่นเชื่อมต่อ

หลังอนุมัติการรัน Python ให้เปิดเทอร์มินัลแรกสำหรับฉากใหม่แบบเบื้องหลัง ใช้ Ctrl+C เพื่อปิดเมื่อเสร็จงาน

~~~powershell
.\Scripts\Start-DockBlender.ps1 -ApprovePython
~~~

ในเทอร์มินัลที่สอง ทดสอบด้วยฉากเริ่มต้นใหม่เท่านั้น

~~~powershell
node Scripts/Test-BlenderMCP.mjs --approve-python
~~~

คาดว่าจะเห็น D07_OK เวอร์ชัน Blender ชื่อฉาก และ MCP_Test ที่สร้างในหน่วยความจำ การพบชื่อเซิร์ฟเวอร์เพียงอย่างเดียวยังไม่ยืนยันว่าทำงานครบวงจร

## การสร้าง DOCK 07 ซ้ำ

- Export-DockRig.py ใช้ Unreal Editor ส่งออกโครงอ้างอิงไปยัง Saved/BlendLab/Rig.fbx เก็บไฟล์อ้างอิงนี้เฉพาะเครื่อง
- Make-Dock07.py สร้างตัวละครและถุงมือใน ArtSource/Dock07 พร้อมภาพ Front, Side, Back และ Detail ใน Saved/BlendLab เรียกผ่านการทดสอบ MCP ในฉากใหม่โดยเพิ่ม --make-dock07 เมื่อได้รับอนุมัติสร้างงานแล้ว เก็บสำเนาก่อนทำซ้ำเพราะชื่อผลลัพธ์คงที่
- Import-Dock07.py นำเข้า /Game/Characters/Dock07 ด้วย Unreal Editor ใช้ Skeleton ของ Manny เดิมและแยกวัสดุจากสกินไอเทม ตรวจภาพก่อนผูกเข้ากับตัวเกมและสร้างชุดแจกใหม่

คำสั่งสำหรับสร้างซ้ำหลังอนุมัติ ใช้ PowerShell จากโฟลเดอร์เกม ปิด Unreal Editor และตรวจต้นฉบับก่อน สร้างฉาก Blender ใหม่ในเทอร์มินัลแรกตามหัวข้อด้านบน จากนั้นรันในอีกเทอร์มินัล

~~~powershell
$editor = 'C:\Program Files\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
function Invoke-DockArtStep([string]$ScriptName) {
    & $editor "$pwd\MyProject.uproject" -run=pythonscript "-script=$pwd\Scripts\$ScriptName.py" "-EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities" -unattended -nop4 -nosound -nullrhi -NoSplash -stdout "-ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=0"
    if ($LASTEXITCODE) { throw "Failed $ScriptName" }
}
Invoke-DockArtStep Export-DockRig
node Scripts/Test-BlenderMCP.mjs --approve-python --make-dock07
if ($LASTEXITCODE) { throw 'Blender generation failed' }
~~~

ตรวจภาพใน Saved/BlendLab แล้วใช้คำสั่งต่อไปนี้เพื่ออัปเดตโมเดล วัสดุ Unreal ที่มีอยู่จะถูกเก็บไว้ หากเปลี่ยนสีใน palette.json ให้ตรวจและปรับวัสดุ Unreal ที่เกี่ยวข้องแยกต่างหาก

~~~powershell
Invoke-DockArtStep Import-Dock07
.\Scripts\Build-Warehouse.ps1 -Target Check
~~~
