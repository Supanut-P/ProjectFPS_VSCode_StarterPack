// Original visual layout in cm. Blender Z up. Convert Y and yaw for Unreal.
// No gameplay collision, spawn actors or lights are written by this script.
import {meshes,out} from './Models.mjs';
import {writeFileSync,mkdirSync} from 'node:fs';
import {join} from 'node:path';
import assert from 'node:assert/strict';

export const scene=[];
function add(id,x,y,z,yaw=0,pitch=0,scale=[1,1,1]) {
  assert(meshes.some(m=>m.id===id));
  scene.push({id,x,y,z,yaw,pitch,scale});
}
for(const s of [-1,1]) {
  const letter=s<0?'A':'B', endRot=-90*s;
  for(const y of [365,900]) add('Lane',0,y*s,2.4,s===1?0:180);
  add('Cargo'+letter,s*845,-s*605,125);
  add('Cargo'+(s<0?'B':'A'),s*418,s*570,125);
  for(const [x,y] of [[1350,232],[1350,82],[1200,82],[1170,-917],[1190,-1067],[99,1062]])
    add('Crate',x*s,-y*s,67);
  add('Crate',1350*s,-82*s,201);
  for(let k=0;k<3;k++) add('Drum'+letter,(1480+70*k)*s,760*s,46);
  add('Dock',0,1260*s,78,s>0?0:180);
  for(const k of [-1,1]) add('Ramp',700*k,1260*s,68,0,-k*21.31);
  add('Barrier',0,247*s,86);
  add('Bay'+letter,s*2072,0,212,endRot);
  for(const k of [-1,1]) add('Mark'+letter,s*2048,903*k,438,endRot);
  for(let j=-2;j<=2;j++) add('Wall',s*2110,j*600,482.5,endRot);
  for(let j=-3;j<=3;j++){
    const rot=s===1?0:180;
    add('Wall',j*600,s*1440,482.5,rot);
    add('Pier',j*600,s*1385,480,rot);
    add('Frost',j*600,s*1396,687,rot);
  }
}
for(let j=-3;j<=3;j++) {
  add('Roof',600*j,0,980);
  add('Truss',600*j,0,730,90);
}
for(const x of [-1400,0,1400]) for(const y of [-850,0,850]) add('Light',x,y,738);
for(const y of [-825,825]) add('Gantry',0,y,850);
for(let i=-5;i<=5;i++) for(let j=-3;j<=3;j++) add('Floor',i*380,j*450,0);
for(const [x,y,z] of [[-1020,-84,130],[-768,215,139],[-650,-286,100],[-345,19,147]])
  add('Beacon',x,-y,z,0,0,[.35,.76,.76]);
assert.equal(scene.length,200);
mkdirSync(out,{recursive:true});
writeFileSync(join(out,'Arena.json'),JSON.stringify(scene,null,2)+'\n');
console.log('Preview instances',scene.length);
