// SHIFT / original Warehouse Duel art. Right handed, cm, X forward, Z up.
// Emit inspectable OBJ for Blender. Keep project content unchanged until art review.
import assert from 'node:assert/strict';
import {mkdirSync, writeFileSync} from 'node:fs';
import {fileURLToPath} from 'node:url';
import {join} from 'node:path';

export const out = fileURLToPath(new URL('../../Saved/Shift/', import.meta.url));
export const palette = {
  void:'14191f', band:'232932', carbon:'354051', iron:'586576', zinc:'87929b',
  lip:'bcc5c6', ivory:'e6dfcc', paint:'dc5523', hot:'ffb638', light:'ffe69a',
  cyan:'7fe8fc', glass:'477485', ocean:'2b5665', teal:'377c89', clay:'924332',
  red:'b55134', golden:'efac30', oak:'946541', ply:'b7895b', wall:'afa99b',
  cement:'837f78', slate:'49535a', frost:'d4f1ff'
};
const sides = [-1,1];
const seq = n => Array.from({length:n},(_,i)=>i);
export const meshes = [];
let points, faces;
function begin(id) {
  points = []; faces = [];
  meshes.push({id,points,faces});
}
const sub = (a,b) => a.map((v,i)=>v-b[i]);
const cross = ([x,y,z],[i,j,k]) => [y*k-z*j,z*i-x*k,x*j-y*i];
const dot = (a,b) => a.reduce((s,v,i)=>s+v*b[i],0);
// Convex end caps and planar side strips. Orient each face away from the solid.
function solid(rings, color, trim=color) {
  const vs = rings.flat();
  const center = [0,1,2].map(j=>vs.reduce((n,p)=>n+p[j],0)/vs.length);
  const loops = rings.map(row=>row.map(p=>points.push(p)-1));
  function face(ids, mat) {
    const [a,b,c] = ids.map(i=>points[i]);
    const n = cross(sub(b,a),sub(c,a));
    assert(Math.hypot(...n)>1e-7 && palette[mat], 'Check face '+mat);
    if (dot(n,sub(a,center))<0) ids=ids.toReversed();
    faces.push({ids,mat});
  }
  face(loops[0],color);
  face(loops.at(-1),color);
  for(let k=1;k<loops.length;k++) {
    const a=loops[k-1], b=loops[k];
    for(const i of seq(a.length)) {
      const j=(i+1)%a.length;
      face([a[i],a[j],b[j],b[i]], loops.length>2 && (k===1||k===loops.length-1)?trim:color);
    }
  }
}
// Chamfered XZ outlines, optionally sheared, with a small bevel along each face.
function panel(mat,x,y,z,w,d,h,cut=0,lean=0,bevel=0,trim=mat,rotate=false) {
  assert(Math.min(w,d,h)>0);
  const b = Math.min(bevel,d*.32,w*.21,h*.21);
  const rings = b ? [[-d/2,b],[b-d/2,0],[d/2-b,0],[d/2,b]] : [[-d/2,0],[d/2,0]];
  solid(rings.map(([v,t])=>{
    const a=w/2-t,c=h/2-t,q=Math.min(cut,.88*a,.88*c);
    const poly = q ? [[-a+q,-c],[a-q,-c],[a,-c+q],[a,c-q],[a-q,c],[-a+q,c],[-a,c-q],[-a,-c+q]]
                   : [[-a,-c],[a,-c],[a,c],[-a,c]];
    return poly.map(([u,r])=>rotate?[x-v,y+u+r*lean,z+r]:[x+u+r*lean,y+v,z+r]);
  }),mat,trim);
}
function disc(mat,x,y,z,r,len,axis=0,n=16,bevel=0,trim=mat) {
  const b=Math.min(bevel,len*.3,r*.3);
  const rings=b?[[-len/2,r-b],[b-len/2,r],[len/2-b,r],[len/2,r-b]]:[[-len/2,r],[len/2,r]];
  solid(rings.map(([v,rad])=>seq(n).map(i=>{
    const a=2*Math.PI*(i+.5)/n, p=rad*Math.cos(a), q=rad*Math.sin(a);
    return axis===0?[x+v,y+p,z+q]:axis===1?[x+p,y+v,z+q]:[x+p,y+q,z+v];
  })),mat,trim);
}
const side = (m,x,y,z,w,d,h,c=0,l=0,b=0,t=m) => {
  for(const s of sides) panel(m,x,y*s,z,w,d,h,c,l,b,t);
};
function pairDisc(m,x,y,z,r,len,n=12) {
  for(const s of sides) disc(m,x,y*s,z,r,len,1,n);
}
const families = [
  ['V',56,'Relay Forge Harbor Atlas'], ['W',46,'Rush Drift Alto Volt'],
  ['T',55,'Anvil Crux Bastion Forge-X'], ['P',62,'Halo Zenith Prism Orbit'],
  ['S',30,'Ember Flint Arc Echo'], ['N',32,'Flux Vela Ion Pulsar']
];
// Four profiles per series. A continuous shell, open bridge, offset spine and twin fins.
function item(f,k) {
  const [prefix,L,names]=families[f], half=L/2;
  begin(prefix+'0'+(k+1));
  Object.assign(meshes.at(-1),{title:names.split(' ')[k],length:L});
  const small=f>=4, heavy=f===2||f===5, D=heavy?8:6.4, H=[7.2,7.9,10,5.6,6,9][f];
  const skin=[['carbon','band','iron','band'],['slate','carbon','iron','slate'],['iron','slate','carbon','band'],['carbon','band','slate','iron'],['iron','carbon','band','slate'],['band','iron','slate','band']][f][k], front=half-[11,3,8,14,5,7][f];
  const rear=small?-half+1.5:[-13,-20,-19,-15][f]+[0,1,-1,2][k];
  const span=front-rear, mid=(front+rear)/2, top=2+H/2;
  panel('void',mid,0,2,span,D-.6,H,1.4,0,.45,'iron');
  panel('carbon',-7,0,-6,5.6,4.9,14,1,.24,.55,'iron');
  for(const i of seq(5)) panel('band',-7.3-i*.36,0,-6-i*1.5,5.8,5.1,.78,.25,.24,.13);
  panel('paint',-8.6,0,-12.3,6,5.3,1.45,.4,.24,.23);
  panel('band',-3.8,0,-6,9,2,.92,.28,0,.18);
  panel('band',.1,0,-3,1.25,2,6,.38,.32,.2);
  if(!small) {
    const back=half+rear;
    for(const s of sides) panel('iron',rear-back*.44,0,2+s*(k===0?1.3:2.7),back*.94,4.1,1.65,.55,0,.28,'zinc');
    panel('band',-half+1.3,0,.6,2.6,6,H+[2,-1,3,4][f],.8,0,.4,'carbon');
    panel(skin,-half+back*.32,0,2.9,back*.52,5.5,k===0?7.7:3.75,1,f===1?0:.23,.38,'zinc');
    panel('paint',-half+3.25,0,2,1.2,5.8,6,.32,.15,.16);
    const depth=[10,3.6,7,4][f], pos=[5,8,7,4][f], lean=[-.28,.36,0,.15][k];
    panel('band',pos,0,2-H*.5-depth*.42,heavy?9:5.6,5,depth+1,1,lean,.42,'iron');
    panel('iron',pos-depth*.4*lean,0,2-H*.5-depth*.84,heavy?9.4:5.9,5.25,1.45,.4,lean,.18);
    for(const i of seq(3)) side('carbon',pos+(i-1)*1.2,2.54,1.8-H*.5-depth*.36,.6,.32,depth*.58,.15,lean);
  } else {
    panel('iron',-half+1.35,0,3,2.7,D-.4,H-2,.8,0,.35);
  }
  // Distinct cooling silhouettes and suspended light cells for each series.
  const free=half-front;
  if(f===3||f===5) {
    for(const s of sides) panel(k===1?'iron':skin,front+free*.42,0,2+s*(H*.35),free*1.16,D*.76,2.15,.67,0,.36,'zinc');
    disc('hot',front+free*.39,0,2,1.04,free*.88,0,12);
  } else {
    disc('band',front+free*.42,0,2,H*.305,free*1.06,0,12,.32,'iron');
    for(const i of seq(3)) disc(i===1?'paint':'iron',front+free*(.21+.18*i),0,2,H*.369,free*.13,0,12,.18,'zinc');
    disc(skin,half-free*.145,0,2,H*.39,free*.29,0,k===2?8:12,.23,'zinc');
    disc('void',half-.05,0,2,H*.276,.14,0,12);
    disc('hot',half+.03,0,2,H*.10,.08,0,12);
  }
  side(skin,mid,D*.5,2,span-.7,1.18,H-1,1,k===1?.19:0,.27,'zinc');
  panel('iron',mid,0,top-.12,span-2,D-.35,1.18,.3,0,.18,'zinc');
  const cell=rear+span*[.32,.34,.28,.29,.34,.34][f];
  if(k===0) {
    side('paint',cell,D*.5+.62,2,span*.48,.54,H*.63,1.1,.42,.16);
    side('band',cell-.5,D*.5+.94,2,span*.34,.25,2.6,.64,.42);
    side('light',cell,D*.5+1.09,2,span*.28,.16,.53,.16,.42);
  } else if(k===1) {
    for(const s of sides) panel('carbon',cell+s*span*.16,0,top+1.7,2,3,4,.46,-s*.42,.24,'iron');
    panel('band',cell,0,top+3.6,span*.34,3.6,1.35,.43,0,.21,'zinc');
    for(const i of seq(3)) side('paint',cell+(i-1)*2.2,D/2+.7,2,1.5,.54,H*.84,.36,-.45,.13);
  } else if(k===2) {
    panel('band',front-span*.28,0,top+.54,span*.52,D-.5,2.4,.62,-.54,.26,'iron');
    for(const [m,r,d] of [['void',H*.58,.86],['iron',H*.49,1.15],['paint',H*.413,1.38],['band',H*.32,1.51],['light',H*.15,1.62]]) pairDisc(m,cell,D/2+d,2,r,.55,16);
  } else {
    for(const s of sides) side(s===1?'paint':'iron',mid,D/2+.62,2+s*H*.26,span*.88,.88,1.66,.65,.6,.23);
    for(const i of seq(4)) side(i===3?'light':'paint',cell+i*1.55-2,D/2+.77,2,.92,.48,1.86,.2,.4);
  }
  const count=[5,5,5,6,3,3][f];
  for(const i of seq(count)) {
    side('void',front-2.7-i*1.42,D/2+1,2,.78,.34,k===3?1.48:H*.43,.27,-.29);
    if(!small) panel('band',front-2.7-i*1.42,0,top+.64,1.02,3,.58,.15,0,.09);
  }
  if(!small && (f===3||k!==1) && f!==1 && f!==2) {
    const r=f===3?2.35:1.38;
    panel('band',cell,0,top+1,6,3,1.8,.48,0,.21);
    disc('carbon',cell,0,top+1+r,r,f===3?17:5,0,10,.3,'zinc');
    for(const s of sides) {
      const x=cell+s*(f===3?8.4:2.4);
      disc('band',x,0,top+1+r,r*1.15,1.24,0,12,.21,'iron');
      disc('glass',x+s*.64,0,top+1+r,r*.58,.08,0,12);
    }
  }
  for(const x of [rear+1.75,front-1.65]) {
    pairDisc('void',x,D/2+.92,2,.67,.44,8);
    pairDisc('zinc',x,D/2+1.18,2,.36,.18,6);
  }
  // Different load-bearing frames for the six fictional relay series.
  if(f===0) {
    panel('band',-19,0,3,12,5.9,4,1,.32,.42,'iron');
    side('carbon',-21,3,1,6,.62,6,1,.58,.17);
    for(const i of seq(4)) side('void',-23+1.4*i,3.35,2,.61,.31,3,.22,.58);
    panel('carbon',front+2,0,2,5.8,6.4,6.1,1,0,.56,'iron');
    panel('band',front+1,0,5.5,1,1.5,3,.3,-.2);
  } else if(f===1) {
    panel('carbon',-13,0,top+.6,14,6.8,2.7,1,.4,.3,'iron');
    panel('band',-.5,0,-6.6,15,3.6,2.35,.95,0,.35,'slate');
    panel('iron',6.2,0,-4.3,4,4,6,.75,.33,.38,'zinc');
    panel('band',-16,0,-4.2,5,5.8,6,.6,-.16,.5,'slate');
    for(const s of sides) panel('iron',13,3.42*s,-.75,13,2.2,4.5,.8,-.35,.34,'slate');
    for(const i of seq(5)) panel('void',13+i*1.5,0,-3.3,1,7.4,1,.3);
  } else if(f===2) {
    panel('carbon',-21,0,1,10,7.9,10,2,.12,.58,'iron');
    panel('band',-6,0,top+.8,24,7.2,2.9,.85,-.5,.44,'iron');
    for(const i of seq(7)) panel('slate',-15+2*i,0,top+2.4,1.4,6.98,.72,.21,0,.11);
    for(const [i,r] of [6.4,5.6,4.65,2.7,1.3].entries())
      disc(['band','iron','carbon','void','paint'][i],7,0,-6,r,9.4+i*.42,1,16,.24,'iron');
    for(const i of seq(8)) pairDisc('zinc',7+4*Math.sin(i*.7854),5.34,-6+4*Math.cos(i*.7854),.36,.41,6);
    for(const s of sides) panel('iron',17,3.95*s,2,7,1.6,9,1,.24,.24);
  } else if(f===3) {
    panel('carbon',-21,0,.25,14,5.9,7,1,.64,.5,'iron');
    panel('iron',-23,0,5.16,11,5,2.7,.7,.4,.4,'slate');
    for(const s of sides) disc('iron',cell+s*4,0,top+3.36,2.79,1.2,0,12,.16,'zinc');
    panel('band',24,0,2,6,4,7,.8,-.23,.4,'iron');
    side('zinc',13,3.55,-1,9,1.33,2.4,.61,.31,.2);
  } else if(f===4) {
    panel('band',-4,0,top+.39,20,6,1.64,.45,0,.28,'slate');
    for(const i of seq(5)) side('void',-12+i*.98,3.26,top,.54,.7,2.08,.18,.25);
    panel('carbon',5,0,-1.63,9,6,2.43,.52,.31,.24,'iron');
    panel('iron',-11,0,top+1.42,2,4,.86,.2);
  } else {
    panel('carbon',-11,0,6.7,10,7,3.43,.8,.27,.4,'iron');
    panel('iron',6,0,-3,7.5,6,4.16,.75,-.5,.32,'zinc');
    for(const i of seq(3)) panel('band',6.5,0,-2-i,6.5,6.5,.45,.1);
    disc('iron',12,0,2,5,2,0,8,.38,'zinc');
  }
  // Rear ID and status indicators remain readable from the owner camera.
  for(const i of seq(3)) panel(i===k%3?'light':'iron',-half-.055,0,1+i*1.08,.23,3.35-i*.5,.52);
  for(const s of sides) {
    panel('band',-half-.08,1.86*s,1,.33,.53,H*.66,.12);
    for(const z of [0,3.63]) disc('zinc',-half-.25,1.85*s,z,.26,.21,0,6);
  }
}
for(const f of seq(6)) for(const k of seq(4)) item(f,k);

// Port modules. Origin at the center of the existing proxy, all dimensions in cm.
function crate() {
  begin('Crate');
  panel('band',0,0,0,138,138,131,3,0,2,'slate');
  for(const s of sides) {
    for(const i of seq(7)) {
      const m=['oak','ply','oak','ply','ply','oak','ply'][i];
      panel(m,(i-3)*17.6,69*s,0,17,3,111,1,0,.8);
      panel(m,69*s,(i-3)*17.6,0,17,3,111,1,0,.8,m,true);
      panel(m,(i-3)*17.6,0,65*s,17,124,3,.6);
    }
    for(const v of sides) {
      panel('iron',s*64,0,v*60,16,144,14,2,0,1,'zinc');
      panel('iron',0,s*65,v*60,126,14,14,2,0,1,'zinc');
      panel('slate',s*65,v*65,0,14,14,116,2,0,1,'zinc');
      for(const z of [-46,46]) {
        disc('lip',64*s,72*v,z,2,1,1,6);
        disc('lip',72*v,64*s,z,2,1,0,6);
      }
    }
    for(const turn of [true,false]) {
      const face=(m,x,z,w,h,l=0,t=71.5)=>panel(m,turn?s*t:x,turn?x:s*t,z,w,2,h,.6,l,.24,m,turn);
      face('ply',0,0,14,107,s);
      face('golden',37*s,-33,30,24,0,73);
      for(const k of [-1,0,1]) face('band',37*s+k*8,-33,4,20,.4,74.3);
      face('ivory',-32*s,32,38,22,0,73);
      for(const i of seq(6)) face('band',-32*s+(i-2)*4,32,1+i%2,13,0,74.4);
    }
  }
}
function container(warm) {
  begin(warm?'CargoB':'CargoA');
  const m=warm?'red':'teal', deep=warm?'clay':'ocean';
  panel(deep,0,0,0,518,211,246,3,0,2);
  for(const s of sides) {
    for(const i of seq(20)) {
      const x=(i-9.5)*24;
      panel(m,x,106*s,0,15,9,221,2,0,2.5);
      panel(m,x,0,122*s,15,192,5,1);
    }
    for(const k of sides) {
      panel('slate',0,s*106,k*117,524,13,16,2,0,1.6,'zinc');
      panel('slate',s*257,k*104,0,15,15,247,2,0,1.5,'zinc');
      panel(m,s*260,k*49,0,95,9,219,4,0,1.5,deep,true);
      for(const z of [-91,0,91]) panel('iron',s*264,k*89,z,7,25,9,1,0,1,'zinc');
      for(const z of [-116,116]) {
        panel('iron',s*257,k*104,z,19,19,18,2,0,1.4,'zinc');
        panel('void',s*267,k*104,z,2,10,6,1);
      }
      for(const dy of [14,69]) {
        disc('zinc',s*266,k*dy,0,2.6,219,2,10);
        for(const z of [-92,-37,35,92]) panel('iron',s*267,k*dy,z,8,10,8,1,0,1,'lip');
        panel('lip',s*270,k*(dy+7),-39,5,25,4,1);
      }
    }
    // Signature slanted double bar and shipping label.
    panel(deep,-115,s*111,24,170,3,84,4,.28);
    for(const i of [-1,1]) panel(i>0?'ivory':'golden',-115+27*i,s*113,24,37,2,62,2,.56);
    panel('ivory',s*265,42,48,3,39,30);
    for(const i of seq(4)) panel('band',s*267,42,40+i*6,1.3,29-i*3,3);
    panel('golden',s*265,-42,48,3,28,28,1);
    for(const i of [-1,1]) panel('band',s*267,-42+6*i,48,6,2,21,1,.43,0,'band',true);
  }
}
function drum(warm) {
  begin(warm?'DrumB':'DrumA');
  const m=warm?'red':'teal';
  disc(m,0,0,0,30,90,2,24,2,'slate');
  disc('ivory',0,0,0,30.2,22,2,24);
  for(const s of sides) {
    for(const z of [17,44]) disc('slate',0,0,z*s,31.3,4,2,24,1,'zinc');
    panel('golden',0,s*30,0,15,1,15,4);
    panel('band',0,s*30.7,0,6,1,9,1,.4);
  }
  disc('iron',0,0,45,28,1.1,2,24);
  disc('zinc',14,8,46,5,2,2,10);
  disc('band',14,8,47,3.4,1.3,2,8);
}
function target() {
  begin('Beacon');
  disc('band',0,0,0,49.9,78,0,16,8,'iron');
  for(const s of sides) {
    for(const [i,r] of [47,41,35,25,16,9].entries())
      disc(['golden','band','ivory','red','ivory','hot'][i],s*(39+2*i),0,0,r,2.2,0,32,.45);
    for(const k of sides) {
      panel('band',45*s,0,35*k,5,4,13);
      panel('band',45*s,35*k,0,5,13,4);
    }
  }
}
function barrier() {
  begin('Barrier');
  panel('cement',0,0,0,314,68,172,7,0,3,'wall');
  for(const s of sides) {
    panel('slate',s*135,0,0,26,70,172,4,0,2,'zinc');
    for(const z of [-63,63]) pairDisc('band',s*135,35,z,4,2,6);
    panel('band',0,35*s,58,244,3,35,1);
    for(const i of seq(9)) panel('golden',(i-4)*25,s*37,58,13,2,34,.4,.54);
    panel('slate',0,s*35,-18,218,3,62,6,0,1,'zinc');
    for(const i of seq(4)) panel('iron',(i-1.5)*51,s*37,-18,46,3,47,5,0,1);
  }
  panel('golden',0,0,84,314,70,7,1,0,1.5);
}
crate(); container(false); container(true); drum(false); drum(true); target(); barrier();

function shutter(warm) {
  begin(warm?'BayB':'BayA');
  const m=warm?'red':'teal';
  panel('band',0,0,0,750,18,420);
  for(const i of seq(21)) panel('zinc',0,-10,i*19-190,748,10,17,1,0,2,'iron');
  for(const s of sides) {
    panel(m,397*s,0,4,48,74,436,3,0,3,'slate');
    panel('band',397*s,-37,-122,41,4,165,2);
    for(const i of seq(5)) panel('golden',397*s,-40,-175+i*28,39,3,13,.5,0);
    panel('band',300*s,-16,16,130,5,55,7);
    for(const k of sides) panel('glass',300*s+29*k,-20,16,54,3,39,4);
    panel('iron',s*345,-20,-176,33,14,61,2);
    panel('golden',s*345,-28,-176,20,3,31,3);
  }
  panel(m,0,0,228,846,74,38,3,0,3,'slate');
  panel('band',0,-39,223,160,15,27,3,0,2);
  for(const i of seq(3)) panel('frost',(i-1)*48,-48,223,43,5,15,2);
  panel('band',0,-19,-202,746,10,13,2);
}
shutter(false); shutter(true);

begin('Dock');
panel('slate',0,0,0,999,245,155,4,0,3);
for(const i of seq(8)) {
  const x=(i-3.5)*124;
  panel('band',x,-122,0,118,6,125,6);
  panel('iron',x,-126,0,104,6,109,5,0,2,'zinc');
  for(const s of sides) panel('slate',x+23*s,-131,0,10,7,102,2,.46*s);
  panel('zinc',x,0,76,122,244,4,1);
}
panel('golden',0,-125,71,999,14,14,1);

begin('Ramp');
panel('slate',0,0,0,432,244,19,2,0,1,'iron');
for(const i of seq(22)) panel('zinc',-199.5+i*19,0,9,7,213,4,.6,0,.7);
for(const s of sides) panel('golden',0,s*115,10,431,9,3,.5);

begin('Pier');
panel('iron',0,0,0,18,61,960,1);
for(const s of sides) {
  panel('slate',0,s*29,0,42,9,960,2,0,1,'iron');
  panel('iron',0,0,s*453,45,65,48,2);
  for(const z of [-264,0,264]) {
    panel('iron',s*12,0,z,6,54,46,2);
    for(const y of [-17,17]) disc('zinc',s*15,y,z,4,3,0,6);
  }
}
panel('golden',0,-42,-398,47,26,156,5,0,3,'hot');
for(const i of seq(5)) panel('band',0,-56,-450+i*26,44,4,10,1);

begin('Frost');
panel('slate',0,0,0,538,23,175,3);
for(const i of seq(8)) for(const s of sides) {
  panel('frost',65*i-227.5,-12,39*s,59,6,72,1);
  panel('glass',65*i-227.5,-15,39*s-34,59,3,4);
}
panel('iron',0,-16,-86,543,21,12,2);

begin('Truss');
for(const s of sides) {
  panel('iron',0,0,111*s,2840,18,21,2,0,2,'zinc');
  panel('slate',0,0,121*s,2845,41,7,1);
}
for(const i of seq(14)) {
  panel('slate',-1300+200*i,0,0,18,15,211,1,i%2?.92:-.92,.85,'iron');
  for(const s of sides) {
    panel('iron',-1300+200*i,s*11,0,32,8,42,5);
    disc('zinc',-1300+200*i,s*16,0,5,4,1,6);
  }
}
begin('Light');
panel('slate',0,0,3,205,61,16,3,0,2,'zinc');
for(const i of seq(4)) disc('frost',0,(i-1.5)*12,-5,5,195,0,10);
for(const i of seq(5)) panel('iron',46*(i-2),0,-8,4,58,8,.5);
for(const s of sides) {
  panel('iron',77*s,0,20,6,6,30,1);
  panel('golden',s*99,0,0,7,62,14,2);
}
begin('Wall');
panel('wall',0,0,0,600,30,965);
for(const i of seq(10)) panel('cement',0,-15,40+i*46,599,6,43,1,0,1,'wall');
panel('slate',0,-17,-354,600,24,250);
panel('golden',0,-30,-232,599,6,10);
for(const i of seq(6)) panel('iron',98*i-245,-30,-360,95,6,212,6,0,1.6,'zinc');
begin('Floor');
panel('slate',0,0,-2,380,450,5);
for(const i of seq(2)) for(const k of sides) panel('cement',i*190-95,k*112.5,.2,188,223,3,1,0,.7,'wall');
for(const s of sides) {
  for(const k of sides) disc('iron',176*s,211*k,1.85,3,.4,2,6);
}
begin('Gantry');
panel('golden',0,0,0,1400,50,68,3,0,2,'hot');
for(const s of sides) {
  panel('slate',0,0,s*35,1408,70,10,1);
  for(const i of seq(9)) panel('band',-620+155*i,s*25,0,56,4,60,1,.6);
}
panel('slate',0,0,-43,182,101,48,4);
disc('iron',0,0,-78,34,126,0,16,2,'zinc');
for(const i of seq(10)) disc('band',i*10-45,0,-78,37,6,0,18);

begin('Lane');
panel('golden',0,0,0,3970,9,.6);
for(const i of seq(14)) panel('ivory',-1885+290*i,22,0,132,6,.6);
begin('Roof');
panel('slate',0,0,0,600,2900,25);
for(const i of seq(12)) panel('iron',i*50-275,0,-14,16,2900,9,1);
for(const side of sides) {
  panel('iron',side*260,0,-21,19,2900,36,1);
  panel('zinc',side*260,0,-38,36,2900,6,1);
}
for(const warm of [false,true]) {
  begin(warm?'MarkB':'MarkA');
  const m=warm?'red':'teal';
  panel('slate',0,0,0,410,18,264,12,0,3,'iron');
  panel(m,0,-11,0,390,8,244,6);
  const ink=(x,z,w,h,l=0)=>panel('ivory',x,-16,z,w,4,h,0,l);
  // Distinct A / B letters and a pair of diagonal bay markers.
  if(warm) {
    ink(-110,0,30,162);
    for(const z of [-68,0,68]) ink(-44,z,104,26);
    for(const z of [-34,34]) ink(12,z,29,60);
  }else {
    for(const s of sides) ink(-54+s*46,0,32,162,.34*-s);
    ink(-54,70,40,22); ink(-54,-22,94,24);
  }
  for(const x of [79,127]) ink(x,-47,29,70,.49);
}
// Validate every part, including winding and edge closure, before writing any files.
export function exportKit() {
  const unique=new Set();
  const files=[];
  const manifest=[];
  for(const mesh of meshes) {
    const {id,points,faces,title,length}=mesh;
    assert(!unique.has(id)); unique.add(id);
    const xyz=points.map(p=>p.map(n=>Number(n.toFixed(5))));
    const lines=['mtllib Shift.mtl','o '+id,...xyz.map(p=>'v '+p.join(' '))];
    const edges=new Set();
    let prev,triangles=0,volume=0;
    for(const {ids,mat} of faces) {
      if(mat!==prev) lines.push('usemtl '+mat);
      prev=mat;
      lines.push('f '+ids.map(i=>i+1).join(' '));
      for(let t=0;t<ids.length;t++) {
        const i=ids[t],j=ids[(t+1)%ids.length];
        assert(!edges.has(i+' '+j),[id,mat,i,j,JSON.stringify(ids.map(a=>xyz[a]))].join(' '));
        edges.add(i+' '+j);
        if(t<2) continue;
        const a=xyz[ids[0]],b=xyz[ids[t-1]],c=xyz[i];
        const n=cross(sub(b,a),sub(c,a));
        assert(Math.hypot(...n)>1e-7,id+' invalid face');
        volume+=dot(a,n)/6;
        triangles++;
      }
    }
    for(const key of edges) assert(edges.has(key.split(' ').reverse().join(' ')),id+' open boundary');
    assert(volume>0);
    const bounds=[0,1,2].map(i=>{
      const values=xyz.map(p=>p[i]);
      return [Math.min(...values),Math.max(...values)];
    });
    if(length) {
      assert(Math.abs(bounds[0][1]-bounds[0][0]-length)<1,id+' length');
      assert(triangles<5500);
    }
    manifest.push({id,title,triangles,bounds});
    files.push([id+'.obj',lines.join('\n')+'\n']);
  }
  assert.equal(manifest.filter(m=>m.title).length,24);
  const mtl=Object.entries(palette).map(([name,hex])=>{
    const rgb=hex.match(/../g).map(x=>(parseInt(x,16)/255)**2.2);
    return 'newmtl '+name+'\nKd '+rgb.join(' ')+'\n';
  });
  mkdirSync(out,{recursive:true});
  for(const [name,data] of files) writeFileSync(join(out,name),data);
  writeFileSync(join(out,'Shift.mtl'),mtl.join('\n'));
  writeFileSync(join(out,'index.json'),JSON.stringify(manifest,null,2)+'\n');
  console.log('Validated '+files.length+' OBJ meshes at '+out);
}
if(process.argv[1]===fileURLToPath(import.meta.url)) exportKit();
