// Run from the project root. Package raw game screenshots as a local comparison figure.
import {readFileSync,writeFileSync} from 'node:fs';
import assert from 'node:assert/strict';
const [base,trial,hostA,hostB] = process.argv.slice(2);
const expanded=process.argv.includes('--expanded');
assert.ok(hostB,'Pass the Before and After DockChecks directories, then the Before and After DuelNetwork directories.');
const shots=[];
function add(title,files,w) {
  const pair=files.map(name=>{
    const img=readFileSync(name);
    assert.equal(img.subarray(0,8).toString('hex'),'89504e470d0a1a0a');
    assert.equal(img.readUInt32BE(16),w);
    assert.equal(img.readUInt32BE(20),w*9/16);
    return "data:image/png;base64,"+img.toString('base64');
  });
  assert.ok(pair[0]!==pair[1],title);
  shots.push({title,pair,w});
}
function solo(n,title,w=1920) {
  add(title,[base,trial].map(folder=>folder+'/Dock'+w+'/Saved/Screenshots/Windows/'+n+'.png'),w);
}
function duel(role,model,title) {
  add(title,[hostA,hostB].map(folder=>folder+'/'+role+'/Saved/Screenshots/Windows/'+role+model+'.png'),1280);
}
solo('Practice','โกดัง · V02');
duel('Host','Kit3','DOCK 07 · มุมโฮสต์');
duel('Guest','Kit21','DOCK 07 · มุมเพื่อน');
solo('Side','ถุงมือ · S01');
solo('Lobby','ล็อบบี้',1280);
solo('Confirm','ร้านค้า · V02',1280);
solo('Practice','โกดัง · 720p',1280);
duel('Guest','Duel','จุดตรวจ · พื้นข้างลังฝั่ง B');
if(expanded) {
  for(const [i,family] of ['Vanguard','Swift','Titan','Specter','Spark','Nova'].entries())
    solo('Family'+i,'ร้านค้า · '+family,1280);
}
const page=`<!doctype html><html lang="th"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Warehouse Duel · ภาพเปรียบเทียบ Phase 1</title>
<style>
*{box-sizing:border-box}body{margin:0;background:#0d141b;color:#f1f5f6;font:16px/1.5 "Leelawadee UI",Tahoma,sans-serif}
main{max-width:1520px;margin:auto;padding:clamp(12px,2.4vw,40px)}
header,nav,footer{display:flex;gap:12px;align-items:center;flex-wrap:wrap}header{justify-content:space-between}
h1{font:700 clamp(18px,2vw,31px)/1.3 Arial;margin:0}h1 span{color:#ffc155}
button,select{font:inherit;color:inherit;background:#203342;border:1px solid #4e6979;border-radius:4px;padding:8px 12px;cursor:pointer}
:focus-visible{outline:3px solid #ffc155;outline-offset:3px}
figure{position:relative;margin:18px 0 12px;aspect-ratio:16/9;overflow:hidden;--at:50%;background:#192630}
figure img{position:absolute;inset:0;width:100%;height:100%;pointer-events:none}
#before{clip-path:inset(0 calc(100% - var(--at)) 0 0)}
i{position:absolute;left:var(--at);height:100%;width:2px;background:white;box-shadow:0 0 6px #000;pointer-events:none}
i:after{content:"↔";display:grid;place-items:center;position:absolute;top:50%;left:0;transform:translate(-50%,-50%);background:#ffc155;color:#111;width:38px;height:38px;border-radius:50%;font:700 24px Arial}
input{position:absolute;inset:0;opacity:0;width:100%;height:100%;margin:0;cursor:ew-resize;touch-action:pan-y}
figure:focus-within{outline:3px solid #ffc155}nav output{margin-left:auto;color:#a8bbc6}p{color:#b2c1c9;margin:.8em 0;max-width:100ch}figure.mono img{filter:grayscale(1)}button[aria-pressed=true]{background:#ffc155;color:#15212b}button:hover{border-color:#ffc155}
@media(max-width:620px){button,select{font-size:14px;padding:7px}nav{gap:6px}nav output{width:100%}}
</style>
<main><header><h1>WAREHOUSE DUEL <span>/ SHIFT</span></h1><select id="scene" aria-label="เลือกมุมภาพ"></select></header>
<figure><img id="after" alt="ภาพทดลองปรับแสงและวัสดุ"><img id="before" alt="ภาพเดิมจากเวอร์ชัน 1.3.0"><i></i><input type="range" id="mix" min="0" max="100" value="50" aria-label="เลื่อนเส้นแบ่งภาพ ซ้ายเป็นภาพเดิม ขวาเป็นภาพทดลอง"></figure>
<nav><button data-value="100">Before · 1.3.0</button><button data-value="50">แบ่งครึ่ง</button><button data-value="0">After · Phase 1</button><button id="gray" aria-pressed="false">ขาวดำ</button><output></output></nav>
<p>เลื่อนเส้นแบ่งหรือใช้ปุ่มลูกศรเพื่อเทียบภาพ ซ้ายเป็นภาพเดิม ขวาเป็นภาพทดลอง เลือกมุมอื่นได้จากเมนูด้านบน</p>
<p id="note" hidden>ดูพื้นด้านขวาติดกับลังไม้ขณะเปลี่ยนช่อง ชุด 1.3.0 มีสี่เหลี่ยมดำในเฟรมนี้</p>
<p>ภาพจากเกม Windows Development ทั้งสองชุด เปลี่ยนแสงและวัสดุในสำเนาทดลอง รูปทรงยังเป็นรุ่นเดิม จังหวะท่ายืนและเวลาใน HUD อาจต่างกันเล็กน้อย</p>
</main>
<script>
const shots=${JSON.stringify(shots)};
const scene=document.querySelector('select'),mix=document.querySelector('input');
for(const [i,s] of shots.entries())scene.add(new Option(s.title,i));
function show(){const s=shots[scene.selectedIndex];document.querySelector("#note").hidden=!s.title.startsWith("จุดตรวจ");document.querySelector('#before').src=s.pair[0];document.querySelector('#after').src=s.pair[1];document.querySelector('output').textContent=s.w+' × '+s.w*9/16+'  /  DX11';}
function slide(){document.querySelector('figure').style.setProperty('--at',mix.value+'%');}
const gray=document.querySelector('#gray');
gray.onclick=()=>gray.setAttribute('aria-pressed',document.querySelector('figure').classList.toggle('mono'));
for(const b of document.querySelectorAll('button[data-value]'))b.onclick=()=>{mix.value=b.dataset.value;slide();};
scene.onchange=show;mix.oninput=slide;show();
</script></html>`;
if(process.argv.includes('--final')){
  assert.ok(expanded);
  writeFileSync('Saved/DawnQA/Warehouse-Duel-140.html',page
    .replaceAll('Phase 1','1.4.0')
    .replace('ภาพทดลองปรับแสงและวัสดุ','ภาพในเกมรุ่น 1.4.0')
    .replaceAll('ขวาเป็นภาพทดลอง','ขวาเป็นรุ่น 1.4.0')
    .replace('เปลี่ยนแสงและวัสดุในสำเนาทดลอง รูปทรงยังเป็นรุ่นเดิม','ปรับโมเดล แสง วัสดุ และท่าเคลื่อนไหวในรุ่น 1.4.0'));
} else writeFileSync(expanded?'Saved/DawnQA/Warehouse-Duel-Dawn.html':'Saved/DawnQA/Warehouse-Duel-Phase1.html',page);
console.log(shots.length+' verified pairs');
