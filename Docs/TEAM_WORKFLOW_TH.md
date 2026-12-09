# Team workflow — 2 developers

## เจ้าของงาน (ข้อเสนอ)

| งาน | Programmer | Art / Level Design / QA |
|---|---|---|
| C++ / networking / match rules | เจ้าของหลัก | ทดสอบ |
| Blueprint gameplay | เจ้าของหลัก | ปรับแต่งเฉพาะไฟล์ที่ตกลงกัน |
| Maps / environment / lighting | Review | เจ้าของหลัก |
| Audio / VFX / animations | เชื่อมระบบ | เจ้าของหลัก |
| UI | เขียน logic | ออกแบบและจัดวาง |

## ให้เพื่อนเข้าร่วม

Owner เพิ่ม GitHub collaborator ผ่าน Settings > Collaborators และให้เพื่อนตอบรับคำเชิญ ติดตั้ง Engine patch, Compiler, SDK และ plugins ที่ตรงกัน แล้วใช้ Git Bash:

```sh
git lfs install
git clone https://github.com/YOUR_USERNAME/ProjectFPS.git
cd ProjectFPS
git lfs pull
```

เปิด .uproject, Compile ถ้ามี prompt และ Generate VS Code workspace ใหม่เฉพาะเครื่อง เพื่อนไม่จำเป็นต้อง apply pack ซ้ำเมื่อไฟล์อยู่ใน repo แล้ว

## Branching แบบง่ายสำหรับทีมเล็ก

- main: เวอร์ชันที่ Compile และเล่นได้
- feature/gameplay: งานระบบเกม
- feature/level-design: งานฉาก

ใช้ feature branch อายุสั้นแยกตาม task ได้เลย ไม่บังคับ develop เพื่อให้ทีม 2 คนรวมงานง่ายขึ้น หากทีมเลือกใช้ develop ตามแผนเดิม ให้ตกลงกันก่อนเริ่มและสร้างทุก feature จาก develop แทน main

ตัวอย่างเริ่มงานใหม่เมื่อ working tree สะอาด:

```sh
git switch main
git pull --ff-only
git switch -c feature/level-design
```

เมื่อทำงานเสร็จ Save All ใน Unreal Editor, ตรวจ diff / status และ commit เฉพาะไฟล์ที่ต้องการ แล้ว Push:

```sh
git status
git add PATH_TO_CHANGED_FILE
git commit -m "feat: add first greybox map"
git push -u origin feature/level-design
```

เปิด Pull Request ให้เพื่อนตรวจ แล้วทดสอบก่อน Merge เข้า main

## ป้องกัน Asset conflict

- .uasset และ .umap เป็น binary จึงไม่ merge แบบโค้ดทั่วไปได้ง่าย
- ตกลงเจ้าของไฟล์ก่อนแก้ Blueprint, Map, Animation Blueprint หรือ Data Asset
- สร้างฉากทดลอง L_Dev_YourName แยกกันใน Content/ProjectFPS/Maps/Dev ผ่าน Content Browser
- ย้าย/เปลี่ยนชื่อ Asset ใน Unreal Editor ไม่ใช่ File Explorer แล้วจัดการ redirectors หลังตรวจ references
- ก่อน pull ให้ Save และปิด Editor เมื่อมีการเปลี่ยน Asset / C++ สำคัญ
- ห้าม force push หรือทิ้งการแก้ไขของเพื่อนโดยไม่ได้ตกลงกัน
- ใช้ GitHub Issues พร้อมไฟล์ BUG_REPORT_TEMPLATE.md เพื่อบันทึกปัญหา

## Asset licensing

ใช้ ASSET_REGISTER.csv จดแหล่งที่มาและเงื่อนไขสิทธิ์ของ Asset ก่อนนำเข้า ตรวจว่าทีมมีสิทธิ์ใช้งานและแบ่งปันใน repo แบบ private ได้
