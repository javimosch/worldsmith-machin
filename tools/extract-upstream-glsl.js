// usage: node tools/extract-upstream-glsl.js <upstream checkout>
// Writes upstream's shared GLSL chunks, verbatim, to src/shaders/upstream/.
const fs = require('fs'), path = require('path');
global.window = { WS: { glsl: {} } };
require(path.resolve(process.argv[2], 'src/shaders/common.js'));
const head = '// From Worldsmith src/shaders/common.js, (c) 2026 Ovidiu Ionescu, MIT (see LICENSE).\n' +
  '// Noise after Inigo Quilez (MIT); pcg3d: Jarzynski & Olano, JCGT 9(3); hashU: Chris Wellons (Unlicense).\n';
for (const k of ['common', 'hash', 'noise', 'cube'])
  fs.writeFileSync(path.join(__dirname, '..', 'src/shaders/upstream', k + '.glsl'), head + window.WS.glsl[k].trim() + '\n');
