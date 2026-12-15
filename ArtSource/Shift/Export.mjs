// Portable art previews. Centimeters Z-up to glTF meters Y-up.
import {writeFileSync,readFileSync} from 'node:fs';
import {join} from 'node:path';
import assert from 'node:assert/strict';
import {meshes,palette,out,exportKit} from './Models.mjs';
import {scene} from './Arena.mjs';

function glb(name, instances) {
  const doc={asset:{version:'2.0',generator:'Warehouse Duel / Shift'},scene:0,
    scenes:[{name,nodes:[]}],nodes:[],meshes:[],materials:[],accessors:[],bufferViews:[],buffers:[]};
  const parts=[];
  let offset=0;
  function data(values,type,target,bounds={}) {
    const arr=type==='VEC3'?new Float32Array(values):new Uint16Array(values);
    const bufferView=doc.bufferViews.push({buffer:0,byteOffset:offset,byteLength:arr.byteLength,target})-1;
    parts.push(Buffer.from(arr.buffer));
    offset+=arr.byteLength;
    if(offset%4) { parts.push(Buffer.alloc(2)); offset+=2; }
    return doc.accessors.push({bufferView,componentType:type==='VEC3'?5126:5123,
      count:type==='VEC3'?values.length/3:values.length,type,...bounds})-1;
  }
  const used=[...new Set(instances.map(i=>i.id))];
  for(const id of used) {
    const src=meshes.find(m=>m.id===id);
    assert(src,id);
    const pts=src.points.map(([x,y,z])=>[x,z,-y].map(v=>Math.fround(v*.01)));
    assert(pts.length<65536);
    const POSITION=data(pts.flat(),'VEC3',34962,{
      min:[0,1,2].map(i=>Math.min(...pts.map(p=>p[i]))),
      max:[0,1,2].map(i=>Math.max(...pts.map(p=>p[i])))
    });
    const primitives=[];
    for(const [mat,faces] of Object.entries(Object.groupBy(src.faces,f=>f.mat))) {
      let material=doc.materials.findIndex(m=>m.name===mat);
      if(material<0) {
        const rgb=palette[mat].match(/../g).map(hex=>(parseInt(hex,16)/255)**2.2);
        const metal=['iron','zinc','lip','slate'].includes(mat);
        material=doc.materials.push({name:mat,pbrMetallicRoughness:{
          baseColorFactor:[...rgb,1],roughnessFactor:metal?.43:.72,metallicFactor:metal?.48:0},
          emissiveFactor:['light','hot','frost'].includes(mat)?rgb:[0,0,0]})-1;
      }
      const indices=[];
      for(const {ids} of faces) for(let i=2;i<ids.length;i++) indices.push(ids[0],ids[i-1],ids[i]);
      primitives.push({attributes:{POSITION},indices:data(indices,'SCALAR',34963),material});
    }
    doc.meshes.push({name:id,primitives});
  }
  for(const {id,x,y,z,yaw,pitch,scale} of instances) {
    const a=yaw*Math.PI/360,b=pitch*Math.PI/360;
    const rotation=[Math.sin(a)*Math.sin(b),Math.sin(a)*Math.cos(b),Math.cos(a)*Math.sin(b),Math.cos(a)*Math.cos(b)];
    doc.scenes[0].nodes.push(doc.nodes.push({mesh:used.indexOf(id),name:id,translation:[x*.01,z*.01,-y*.01],
      scale:[scale[0],scale[2],scale[1]],rotation})-1);
  }
  doc.buffers.push({byteLength:offset});
  const json=JSON.stringify(doc);
  const text=Buffer.from(json+' '.repeat((4-json.length%4)%4));
  const word=n=>{const b=Buffer.alloc(4);b.writeUInt32LE(n);return b;};
  const bytes=Buffer.concat([Buffer.from('glTF'),word(2),word(28+text.length+offset),
    word(text.length),Buffer.from('JSON'),text,word(offset),Buffer.from('BIN\0'),...parts]);
  const file=join(out,name+'.glb');
  writeFileSync(file,bytes);
  const check=readFileSync(file);
  assert.equal(check.readUInt32LE(8),check.length);
  const end=20+check.readUInt32LE(12);
  const loaded=JSON.parse(check.toString('utf8',20,end));
  assert.equal(loaded.nodes.length,instances.length);
  assert.equal(loaded.buffers[0].byteLength,check.length-end-8);
  for(const node of loaded.nodes) assert(loaded.meshes[node.mesh]?.name===node.name);
  for(const {primitives} of loaded.meshes) for(const p of primitives) {
    const a=loaded.accessors[p.indices],v=loaded.bufferViews[a.bufferView];
    assert.equal(a.count%3,0);
    assert(loaded.materials[p.material]);
    for(let i=0;i<a.count;i++) assert(check.readUInt16LE(end+8+v.byteOffset+2*i)<loaded.accessors[p.attributes.POSITION].count);
  }
  console.log(name,loaded.meshes.length,'meshes',loaded.nodes.length,'instances',bytes.length,'bytes');
}
exportKit();
writeFileSync(join(out,'Palette.json'),JSON.stringify(palette,null,2)+'\n');
glb('Shift-Arena',scene);
glb('Shift-Catalog',meshes.filter(m=>m.title).map(({id},i)=>({
  id,x:72*(i%4),y:0,z:36*(5-Math.floor(i/4)),yaw:0,pitch:0,scale:[1,1,1]
})));
