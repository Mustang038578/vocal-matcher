/* Minimal WAV reader/writer for Node tests (PCM16 / PCM24 / float32). */
'use strict';
const fs = require('fs');
function readWav(path) {
  const b = fs.readFileSync(path);
  if (b.toString('ascii', 0, 4) !== 'RIFF' || b.toString('ascii', 8, 12) !== 'WAVE') throw new Error('not a WAV: ' + path);
  let off = 12, fmt = null, data = null;
  while (off + 8 <= b.length) {
    const id = b.toString('ascii', off, off + 4), size = b.readUInt32LE(off + 4);
    if (id === 'fmt ') fmt = { format: b.readUInt16LE(off + 8), ch: b.readUInt16LE(off + 10), sr: b.readUInt32LE(off + 12), bits: b.readUInt16LE(off + 22) };
    if (id === 'data') data = b.subarray(off + 8, off + 8 + size);
    off += 8 + size + (size & 1);
  }
  if (!fmt || !data) throw new Error('bad WAV');
  const bps = fmt.bits / 8, frames = Math.floor(data.length / (bps * fmt.ch));
  const isFloat = fmt.format === 3 || (fmt.format === 0xfffe && fmt.bits === 32);
  const channels = Array.from({ length: fmt.ch }, () => new Float32Array(frames));
  for (let i = 0; i < frames; i++) for (let c = 0; c < fmt.ch; c++) {
    const p = (i * fmt.ch + c) * bps;
    let v;
    if (isFloat) v = data.readFloatLE(p);
    else if (fmt.bits === 16) v = data.readInt16LE(p) / 32768;
    else if (fmt.bits === 24) v = data.readIntLE(p, 3) / 8388608;
    else throw new Error('unsupported bits ' + fmt.bits);
    channels[c][i] = v;
  }
  return { sampleRate: fmt.sr, channels };
}
function writeWav16(path, buf) {
  const ch = buf.channels.length, n = buf.channels[0].length;
  const b = Buffer.alloc(44 + n * ch * 2);
  b.write('RIFF', 0); b.writeUInt32LE(36 + n * ch * 2, 4); b.write('WAVE', 8); b.write('fmt ', 12);
  b.writeUInt32LE(16, 16); b.writeUInt16LE(1, 20); b.writeUInt16LE(ch, 22); b.writeUInt32LE(buf.sampleRate, 24);
  b.writeUInt32LE(buf.sampleRate * ch * 2, 28); b.writeUInt16LE(ch * 2, 32); b.writeUInt16LE(16, 34); b.write('data', 36); b.writeUInt32LE(n * ch * 2, 40);
  for (let i = 0; i < n; i++) for (let c = 0; c < ch; c++) b.writeInt16LE(Math.max(-32768, Math.min(32767, Math.round(buf.channels[c][i] * 32767))), 44 + (i * ch + c) * 2);
  fs.writeFileSync(path, b);
}
module.exports = { readWav, writeWav16 };
