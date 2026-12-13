# ใช้ Codex กับ Warehouse Duel

เปิดโฟลเดอร์ที่มี `MyProject.uproject` แล้วเริ่มแชตในโปรเจกต์นี้ พิมพ์งานเป็นภาษาไทยได้เลย
[AGENTS.md](../AGENTS.md) ระบุจุดเริ่มอ่านโค้ดและวิธีตรวจงาน ส่วนสกิลใน
[`.agents/skills`](../.agents/skills) ใช้เฉพาะใน repo นี้ พิมพ์ `$projectfps-` เพื่อเลือกเอง
หรือให้ Codex เลือกตามคำขอได้

## ตัวอย่างคำสั่ง

| สกิล | ลองพิมพ์ในแชต |
| --- | --- |
| [บิลด์](../.agents/skills/projectfps-build/SKILL.md) | `$projectfps-build ตรวจความพร้อมด้วย Target Check แล้วบอกว่าอะไรยังไม่ได้ทดสอบ` |
| [เกมเพลย์](../.agents/skills/projectfps-gameplay/SKILL.md) | `$projectfps-gameplay ไล่สาเหตุที่ปุ่มวิ่งค้างหลังเปิดเมนู แล้วเพิ่มวิธีทดสอบซ้ำ` |
| [ผู้เล่นสองคน](../.agents/skills/projectfps-multiplayer/SKILL.md) | `$projectfps-multiplayer อ่านล็อก Host และ Guest รอบล่าสุด หาเหตุการณ์แรกที่คะแนนไม่ตรงกัน ถ้าหลักฐานไม่พอให้ระบุด้วย` |
| [เมนูและ HUD](../.agents/skills/projectfps-ui/SKILL.md) | `$projectfps-ui ตรวจว่าปิดหน้าเข้าห้องแล้วเมาส์และปุ่ม Esc กลับมาทำงานถูกต้องหรือไม่` |
| [ฉากและไฟล์เกม](../.agents/skills/projectfps-content/SKILL.md) | `$projectfps-content ตรวจ LFS และรายการแผนที่ที่แพ็กไปกับเกม โดยไม่แก้ไฟล์ฉาก` |
| [ประสิทธิภาพ](../.agents/skills/projectfps-performance/SKILL.md) | `$projectfps-performance วางวิธีวัด 60 FPS ที่ 1080p Medium แยกฝั่งโฮสต์และผู้เข้าร่วม` |

## ตรวจหลังย้ายเครื่องหรือเปลี่ยนสกิล

1. เปิด Codex CLI ในโฟลเดอร์โปรเจกต์หรือ `Source/MyProject` แล้วใช้ `/skills` ตรวจชื่อทั้งหก ถ้ารายการยังไม่อัปเดตให้เปิด Codex ใหม่
2. ลองคำสั่งแถวแรก ผลควรมีจำนวนแพ็กเกจที่ตรวจจริงหรือสาเหตุที่ตรวจไม่ได้ คำสั่งเดียวกันใน PowerShell คือ `.\Scripts\Build-Warehouse.ps1 -Target Check`
3. ถ้าเปลี่ยน C++ ให้ตรวจด้วย `-Target Editor` และรายงานใหม่ใน `Saved/DuelTests` หากแก้ระบบห้องให้ใช้ชุด Development ที่มีการแก้นั้นแล้วตรวจล็อกทั้งสองฝั่งใน `Saved/DuelNetwork` ตาม [README](../README.md)

แยกผลตรวจไฟล์ ผลบิลด์ ผลเล่นสองโปรเซส และผลเล่นจริงสองเครื่องออกจากกันทุกครั้งที่รายงาน
การตั้งค่านี้ไม่เปิดบริการเบื้องหลัง ไม่เปลี่ยนค่าระดับเครื่อง และไม่เผยแพร่เกม

## แหล่งอ้างอิงสำหรับผู้ดูแล

- [คู่มือสกิล Codex](https://learn.chatgpt.com/docs/build-skills) และ [AGENTS.md](https://learn.chatgpt.com/docs/agent-configuration/agents-md)
- [ชุดหัวข้อ Unreal Engine 5.9](https://github.com/kevinpbuckley/unreal-engine-skills/tree/acb94992f1a16f0888628fb54791d84663805ea9) และ [ชุด UE 5.8 สำหรับเทียบหัวข้อ](https://github.com/quodsoler/unreal-engine-skills/tree/f3742d7b688690810df369802b90430324e380b9) ใช้ประกอบการเลือกหัวข้อเท่านั้น สกิลทั้งหกเขียนขึ้นจากโค้ดและสคริปต์ของโปรเจกต์
- หากต้องวิเคราะห์บิลด์หรืออ่านล็อกเพิ่มเติม ดูคู่มือใน `Engine/Extras/AgentTools/Skills` ของ UE 5.9 ที่ติดตั้งไว้ ตรวจ API กับ header ของเวอร์ชันที่ใช้บิลด์
