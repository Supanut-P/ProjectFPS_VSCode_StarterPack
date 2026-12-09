# ProjectFPS — VS Code Starter Pack

แพ็กไฟล์ตั้งต้นสำหรับทีม 2 คนบน Windows และ UE5 C++ + Blueprint

**ยังไม่ใช่เกมหรือ Unreal Project ที่เปิดเล่นได้ทันที**: ไม่มี .uproject, Source ของ Unreal Template, .uasset หรือไฟล์ Engine ให้สร้าง First Person C++ Template ผ่าน Unreal Editor ก่อน เพื่อให้ได้ asset และ source ตรงกับ Engine ที่ติดตั้ง

## วิธีใช้แบบเร็ว

1. ติดตั้ง Unreal Engine, VS Code, Visual Studio Build Tools (MSVC + SDK), Git, Git LFS ตาม `ProjectFiles/Docs/SETUP_TH.md`
2. สร้าง Games > First Person > C++ > Desktop > Scalable ชื่อ ProjectFPS ใน `D:\GameDev\ProjectFPS`
3. แตก ZIP ไว้คนละโฟลเดอร์กับเกม เช่น `D:\Downloads\ProjectFPS_VSCode_StarterPack`
4. คลิกขวาในโฟลเดอร์แพ็กที่มี apply-pack.sh แล้วเปิด Git Bash Here (หากเมนูไม่ปรากฏ เปิด Git Bash และ cd ไปที่โฟลเดอร์แพ็ก)
5. รันคำสั่ง (แก้ path ให้ตรงกับเครื่อง):

```bash
bash ./apply-pack.sh /d/GameDev/ProjectFPS
```

สคริปต์คัดลอกไฟล์ที่ยังไม่มีเท่านั้น ไม่แก้ Source, Config หรือ Content ของ Unreal และไม่ติดตั้งโปรแกรม ไม่ commit/push เอง หากมี SKIP ให้ตรวจและรวมไฟล์เดิมกับไฟล์ใน ProjectFiles ด้วยตัวเองก่อน Git init/add

**ทางเลือกไม่ใช้สคริปต์:** คัดลอกไฟล์ทั้งหมดภายใน ProjectFiles (รวมไฟล์ชื่อขึ้นต้นด้วยจุดและโฟลเดอร์ย่อย) ไปข้าง ProjectFPS.uproject ตรวจไฟล์ซ้ำก่อนคัดลอก ห้ามทับไฟล์เดิมโดยไม่ตรวจสอบ

6. อ่าน `Docs/SETUP_TH.md` ในโปรเจกต์ เพื่อตั้ง Unreal ให้ใช้ VS Code และ Generate workspace แล้ว Build/ตั้ง Git LFS
7. อ่าน `Docs/TEAM_WORKFLOW_TH.md` เพื่อเชิญเพื่อน Clone และแบ่งงาน

## ไฟล์ในแพ็ก

- apply-pack.sh — คัดลอกไฟล์ตั้งต้นโดยไม่เขียนทับของเดิม
- ProjectFiles/.gitignore — กันไฟล์ generated/local
- ProjectFiles/.gitattributes — LFS สำหรับ Unreal assets
- ProjectFiles/.editorconfig — รูปแบบ code
- ProjectFiles/.vscode/extensions.json — extension recommendations
- ProjectFiles/.github/pull_request_template.md — checklist ก่อน merge
- ProjectFiles/README.md — ภาพรวมโปรเจกต์
- ProjectFiles/Docs/ — คู่มือติดตั้ง, workflow, roadmap, bug report และทะเบียนสิทธิ์ asset

## ขอบเขตการตรวจสอบ

แพ็กได้รับการทดสอบการคัดลอกไฟล์ด้วย Bash บน Linux และตรวจโครงสร้าง Git config แล้ว แต่ยังไม่ได้ Build Unreal, ทดสอบ Windows/Git Bash จริง หรือทดสอบการ upload Git LFS บน GitHub เพราะไม่มี Unreal/MSVC/Git LFS และเครื่อง Windows ในสภาพแวดล้อมนี้ ให้ทดสอบตาม Phase 0 checklist บนเครื่องของทีม
