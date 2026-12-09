# Setup: Windows + UE5 + Visual Studio Code

## 1. ติดตั้งเครื่องมือ

ทั้งสองคนใช้ Engine patch เดียวกัน: เป้าหมาย 5.8.4 ถ้ามีใน Launcher หรือเลือก patch ที่ทั้งคู่ติดตั้งได้และตกลงร่วมกันก่อนสร้างโปรเจกต์

1. Epic Games Launcher: https://www.unrealengine.com/download
2. Unreal Engine: ติดตั้งผ่าน Launcher
3. VS Code: https://code.visualstudio.com/ (เลือก Add to PATH ถ้ามี)
4. Visual Studio Build Tools: https://visualstudio.microsoft.com/downloads/ (เลือก Tools for Visual Studio > Build Tools)
5. Git for Windows: https://git-scm.com/download/win (เลือก Git Bash และ Git LFS ถ้ามี)
6. Git LFS: https://git-lfs.com/ (ติดตั้งแยกเมื่อ git lfs version ใช้ไม่ได้)
7. GitHub Desktop (เสริม): https://desktop.github.com/
8. Blender และ Audacity (ตามหน้าที่): https://www.blender.org/download/ และ https://www.audacityteam.org/download/

ไม่จำเป็นต้องติดตั้ง Visual Studio Community ตัวเต็ม ให้ลง Build Tools ด้วย workload Desktop development with C++ พร้อม MSVC x64/x86 และ Windows SDK ที่ UE เวอร์ชันนั้นรองรับ หาก UBT แจ้ง preferred toolchain ให้เพิ่ม MSVC รุ่นนั้นใน Individual components ของ Visual Studio Installer อย่าติดตั้งรุ่น preview โดยไม่จำเป็น

ติดตั้ง VS Code extensions ใน PowerShell หรือ Git Bash:

```sh
code --install-extension ms-vscode.cpptools-extension-pack
code --install-extension ms-dotnettools.csharp
```

ตรวจสอบคำสั่ง (ถ้าหา code ไม่เจอ ให้เปิด VS Code แล้วลงผ่าน Extensions หรือเปิด Terminal ใหม่):

```sh
code --version
git --version
git lfs version
```

## 2. สร้างโปรเจกต์ด้วย Unreal Editor

1. เปิด UE ผ่าน Epic Games Launcher
2. Games > First Person > C++ > Desktop > Scalable > Variant None (ถ้ามี) > Starter Content Off (ถ้ามี)
3. ชื่อ ProjectFPS; Location ตัวอย่าง D:\GameDev\ (ไม่เก็บใน OneDrive)
4. กด Create และรอ Compile จน Editor เปิดได้
5. กด Play ทดสอบการเดินและกล้อง แล้ว Save All
6. นำไฟล์ starter pack มาวางข้าง ProjectFPS.uproject โดยใช้ apply-pack.sh ตาม START_HERE_TH.md ใน ZIP หรือนำไฟล์จาก ProjectFiles มาคัดลอกเอง ห้ามทับไฟล์เดิมโดยไม่ตรวจสอบ

## 3. สร้าง VS Code workspace

1. ใน Unreal Editor: Edit > Editor Preferences > General > Source Code > Source Code Editor > Visual Studio Code
2. Restart Editor
3. Tools > Refresh Visual Studio Code Project (บางรุ่นเมนูอาจชื่อใกล้เคียง)
4. เปิด ProjectFPS.code-workspace ที่ Unreal สร้างในโฟลเดอร์โปรเจกต์ ไม่ใช่เปิด ZIP แทน
5. ใน VS Code เลือก Run and Debug > Launch ProjectFPSEditor (Development) หรือชื่อที่ใกล้เคียง
6. ปิด Unreal Editor ก่อน full build / F5 เพื่อหลีกเลี่ยงความขัดแย้งกับ Live Coding; F5 จะ Build และเปิด Editor ตาม workspace ที่ Unreal สร้าง
7. เมื่อเพิ่ม C++ class/module หรือเปลี่ยน Engine ให้ Refresh workspace ใหม่ ไม่ Commit workspace หรือ c_cpp_properties.json ที่มี path เฉพาะเครื่อง

ถ้า IntelliSense ขึ้นแดง แต่ Build ผ่าน ให้ตรวจสอบ configuration และ Refresh workspace ก่อนแก้โค้ด

## 4. ตั้ง Git และ Git LFS ก่อน git add ครั้งแรก

เปิด Terminal ในโฟลเดอร์ ProjectFPS ที่มี .uproject แล้วรัน:

```sh
git init
git branch -M main
git lfs install
git lfs version
git check-attr filter -- Content/Test.uasset Content/Test.umap
```

ผลสองไฟล์ต้องเป็น `filter: lfs` แม้ไฟล์ตัวอย่างไม่มีอยู่จริง

หาก apply-pack แจ้ง SKIP สำหรับ .gitignore หรือ .gitattributes ให้เปิดไฟล์เดิม เทียบกับไฟล์ใน ProjectFiles และรวมกฎที่ขาดก่อนดำเนินการ อย่าใช้คำสั่งตั้งต้นนี้กับ repo ที่มี commit แล้วโดยไม่ตรวจสอบ โดยเฉพาะคำสั่งเปลี่ยนชื่อ branch

ตั้ง Git identity ถ้ายังไม่เคยตั้ง (เปลี่ยนเป็นข้อมูลของตัวเอง):

```sh
git config user.name "YOUR_NAME"
git config user.email "YOUR_EMAIL_OR_GITHUB_NOREPLY_EMAIL"
git add .
git status --short
git lfs ls-files
```

ตรวจสอบว่าไฟล์ .uasset/.umap ของโปรเจกต์อยู่ใน Git LFS และไม่มี Binaries, Intermediate, Saved หรือ DerivedDataCache ในรายการ staged ก่อน Commit:

```sh
git commit -m "chore: initialize Unreal FPS project"
```

สร้าง Private Repository ชื่อ ProjectFPS ที่ https://github.com/new (ไม่เลือกสร้าง README/.gitignore ซ้ำ) แล้วเปลี่ยน YOUR_USERNAME เป็นชื่อจริง:

```sh
git remote add origin https://github.com/YOUR_USERNAME/ProjectFPS.git
git push -u origin main
```

ตรวจโควตา Git LFS ก่อนเพิ่ม Asset ใหญ่ และอย่า Commit token หรือรหัสผ่าน

## 5. ทดสอบ Multiplayer เบื้องต้น

ใน Play options เลือก Number of Players = 2, Net Mode = Play as Listen Server, Play Mode = New Editor Window

ทดสอบว่าเปิดได้ 2 หน้าต่างและตัวละครเคลื่อนที่ได้ ตรวจสอบการมองเห็นผู้เล่นคนอื่นด้วย (ขึ้นกับ template/mesh ที่ใช้) ขั้นตอนนี้ไม่ใช่การยืนยันว่าระบบยิงหรือ replication ที่เขียนเองทำงานแล้ว

## 6. Troubleshooting

- No compiler found: ตรวจ Desktop development with C++, MSVC x64/x86 และ SDK ใน Visual Studio Installer
- Missing modules: ปิด Editor แล้ว Build target ProjectFPSEditor (Development) ด้วย workspace หรือเปิด .uproject เพื่อให้ UE rebuild หากมี prompt
- git lfs ใช้ไม่ได้: ติดตั้ง Git LFS ก่อน git add / clone ใหม่
- Asset เปิดไม่ได้หลัง clone: git lfs pull และตรวจว่า Engine patch/Plugin ตรงกัน
- ไม่พบเมนู VS Code: ตรวจ Source Code Editor และ Visual Studio Code source accessor plugin แล้ว restart
- ไม่ต้องลง Node.js, Docker, Database หรือเช่า Dedicated Server ในขั้นนี้

## เอกสารทางการ

- UE VS Code: https://dev.epicgames.com/documentation/en-us/unreal-engine/setting-up-visual-studio-code-for-unreal-engine
- UE 5.8.4 hotfix: https://forums.unrealengine.com/t/5-8-4-hotfix-released/2842775
- MSVC: https://learn.microsoft.com/en-us/cpp/overview/acquire-msvc
- Git LFS: https://docs.github.com/en/repositories/working-with-files/managing-large-files
