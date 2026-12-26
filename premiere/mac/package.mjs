// Puts the macOS plugin together: node package.mjs <arm64 program> <x86_64 program> <output folder>
// Writes OpenEmulation.plugin with a universal program, Info.plist and the PiPL resource that tells Adobe apps what the plugin is.
import fs from 'fs'; import path from 'path';
const [arm, intel, out] = process.argv.slice(2), VERSION = '0.6.0', NUMBER = 196609;  // NUMBER is PF_VERSION(0, 6, 0, DEVELOP, 1) from OpenEmulation.cpp
const cpp = fs.readFileSync(new URL('../OpenEmulation.cpp', import.meta.url), 'utf8'); if (!cpp.includes(`== ${NUMBER},`)) throw Error('version number differs from OpenEmulation.cpp');

// --- universal program: a small table of contents, then both programs on 16 KB boundaries
const A = 1 << 14, parts = [[0x01000007, 3, fs.readFileSync(intel)], [0x0100000c, 0, fs.readFileSync(arm)]], head = Buffer.alloc(8 + 20 * parts.length); let at = A;
head.writeUInt32BE(0xcafebabe, 0); head.writeUInt32BE(parts.length, 4);
const places = parts.map(([cpu, sub, data], i) => { if (data.readUInt32LE(0) !== 0xfeedfacf || data.readUInt32LE(4) !== cpu) throw Error('unexpected program type');
  [cpu, sub, at, data.length, 14].forEach((v, k) => head.writeUInt32BE(v, 8 + i * 20 + k * 4)); const p = at; at = Math.ceil((at + data.length) / A) * A; return p; });
const fat = Buffer.alloc(places.at(-1) + parts.at(-1)[2].length); head.copy(fat); parts.forEach((p, i) => p[2].copy(fat, places[i]));

// --- PiPL: a list of properties, big-endian, each padded to 4 bytes. Same content as OpenEmulationPiPL.r.
const long = (...v) => { const b = Buffer.alloc(4 * v.length); v.forEach((n, i) => b.writeUInt32BE(n >>> 0, i * 4)); return b; }, short = (...v) => { const b = Buffer.alloc(2 * v.length); v.forEach((n, i) => b.writeUInt16BE(n, i * 2)); return b; };
const pstr = s => Buffer.concat([Buffer.from([s.length]), Buffer.from(s, 'ascii')]);
const prop = (key, data) => Buffer.concat([Buffer.from('8BIM' + key, 'ascii'), long(0, data.length), data, Buffer.alloc(-data.length & 3)]);
const props = [prop('kind', Buffer.from('eFKT')), prop('name', pstr('OpenEmulation')), prop('catg', pstr('OpenEmulation')), prop('ma64', pstr('EffectMain')), prop('mi64', pstr('EffectMain')),
  prop('ePVR', short(2, 0)), prop('eSVR', short(13, 29)), prop('eVER', long(NUMBER)), prop('eINF', short(0)), prop('eGLO', long(0x4)), prop('eGL2', long(0x8000000)),
  prop('eMNA', pstr('OpenEmulsion Film')), prop('aeFL', long(0))];
const pipl = Buffer.concat([long(0, props.length), ...props]);
// --- resource file with that single resource, id 16000
const data = Buffer.concat([long(pipl.length), pipl]), mapAt = 256 + data.length, map = Buffer.alloc(28 + 2 + 8 + 12), fork = Buffer.concat([long(256, mapAt, data.length, map.length), Buffer.alloc(240), data, map]);
fork.copy(map, 0, 0, 16); map.writeUInt16BE(28, 24); map.writeUInt16BE(map.length, 26); map.write('PiPL', 30, 'ascii'); map.writeUInt16BE(0, 34); map.writeUInt16BE(10, 36);
map.writeUInt16BE(16000, 38); map.writeUInt16BE(0xffff, 40); map.copy(fork, mapAt);

const plist = `<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
${Object.entries({ CFBundleDevelopmentRegion: 'en', CFBundleExecutable: 'OpenEmulation', CFBundleIdentifier: 'io.github.adamsaldev.OpenEmulation', CFBundleInfoDictionaryVersion: '6.0', CFBundleName: 'OpenEmulation',
  CFBundlePackageType: 'eFKT', CFBundleShortVersionString: VERSION, CFBundleSignature: 'FXTC', CFBundleVersion: VERSION, LSMinimumSystemVersion: '12.0', NSHumanReadableCopyright: 'MIT License' }).map(([k, v]) => `\t<key>${k}</key>\n\t<string>${v}</string>`).join('\n')}
</dict>
</plist>
`;
const root = path.join(out, 'OpenEmulation.plugin', 'Contents'); for (const d of ['MacOS', 'Resources']) fs.mkdirSync(path.join(root, d), { recursive: true });
fs.writeFileSync(path.join(root, 'MacOS/OpenEmulation'), fat, { mode: 0o755 }); fs.writeFileSync(path.join(root, 'Resources/OpenEmulation.rsrc'), fork);
fs.writeFileSync(path.join(root, 'Info.plist'), plist); fs.writeFileSync(path.join(root, 'PkgInfo'), 'eFKTFXTC');
console.log(`OpenEmulation.plugin ${VERSION}: program ${fat.length} bytes, PiPL ${pipl.length} bytes, ${props.length} properties`);
