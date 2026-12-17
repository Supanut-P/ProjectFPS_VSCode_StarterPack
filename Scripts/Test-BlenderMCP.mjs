// One project-scoped smoke test using the real Lab stdio transport.
// This client never accepts arbitrary code from the command line.
import { spawn } from 'node:child_process';
import { createInterface } from 'node:readline';
import { fileURLToPath } from 'node:url';
import { resolve } from 'node:path';
import { once } from 'node:events';

if (!process.argv.includes('--approve-python')) {
  throw Error('Obtain user approval for Blender Python before running this test');
}
const jobs = process.argv.slice(2).filter(arg => arg !== '--approve-python');
if (jobs.length > 1 || jobs.some(job => !['--make-dock07', '--make-shift', '--make-dawn', '--make-dawn-full'].includes(job))) {
  throw Error('Select one approved project scene only');
}
const root = fileURLToPath(new URL('../', import.meta.url));
const lab = resolve(root, 'Saved/BlendLab');
const proc = spawn(resolve(lab, 'env/Scripts/python.exe'), ['-m', 'blmcp'], {
  cwd: resolve(lab, 'Verified'), stdio: ['pipe', 'pipe', 'inherit'], windowsHide: true,
  env: {...process.env, BLENDER_MCP_HOST:'127.0.0.1', BLENDER_MCP_PORT:'9876'}
});
const output = createInterface({input:proc.stdout})[Symbol.asyncIterator]();
const timer = setTimeout(() => proc.kill(), 310000);
let seq = 0;
function send(msg) {
  proc.stdin.write(JSON.stringify({jsonrpc:'2.0', ...msg}) + '\n');
}
async function call(method, params) {
  send({id:++seq, method, params});
  for (;;) {
    const row = await output.next();
    if (row.done) throw Error('MCP closed during ' + method);
    const msg = JSON.parse(row.value);
    if (msg.id !== seq) continue;
    if (msg.error || msg.result?.isError) throw Error(JSON.stringify(msg));
    return msg.result;
  }
}
try {
  await once(proc, 'spawn');
  const hello = await call('initialize', {protocolVersion:'2025-06-18', capabilities:{},
    clientInfo:{name:'warehouse-duel',version:'1.3.0'}});
  console.log(hello.serverInfo);
  send({method:'notifications/initialized'});
  const {tools} = await call('tools/list', {});
  const tool = tools.find(t => t.name === 'execute_blender_code');
  if (!tool) throw Error('Missing Python tool: ' + tools.map(t => t.name));
  const execute = async code => {
    const reply = await call('tools/call', {name:tool.name, arguments:{code}});
    const text = reply.content.map(c => c.text).join('\n');
    console.log(text);
    if (!text.includes('D07_OK') || /Traceback \(most recent/.test(text)) throw Error('Missing proof');
  };
  await execute([
    'import bpy',
    'assert not bpy.data.filepath and bpy.app.background',
    'assert set(bpy.data.objects.keys()) == {"Camera","Cube","Light"}',
    'bpy.ops.mesh.primitive_uv_sphere_add(radius=.1)',
    'bpy.context.object.name = "MCP_Test"',
    'result = {"D07_OK": [bpy.app.version_string, bpy.context.scene.name, list(bpy.data.objects.keys())]}'
  ].join('\n'));
  if (jobs.length) {
    const script = {'--make-shift':'Make-Shift.py', '--make-dock07':'Make-Dock07.py',
      '--make-dawn':'Make-Dawn.py', '--make-dawn-full':'Make-Dawn.py'}[jobs[0]];
    const path = JSON.stringify(resolve(root, 'Scripts', script));
    if (jobs[0] === '--make-dawn-full') {
      const grain = JSON.stringify(resolve(root, 'Scripts','Dawn-Grain.py'));
      await execute(`import runpy,bpy\nrunpy.run_path(${path},init_globals={"stage":"full"})\nrunpy.run_path(${grain})\nresult = {"D07_OK": bpy.data.filepath}`);
    } else await execute('import runpy\nrunpy.run_path(' + path + ')\nimport bpy\nresult = {"D07_OK": bpy.data.filepath}');
  }
} finally {
  proc.stdin.end();
  timer.unref();
}
