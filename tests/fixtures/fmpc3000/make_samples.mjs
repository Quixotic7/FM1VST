// SPDX-License-Identifier: GPL-3.0-only
// The FMPC3000 core's test samples (core_fmpc3000.cmake RUN_ARGS --sysex): FMPC3000 has no built-in sounds, so a
// fresh FM-1 (and a fresh core) is silent until the web editor fills its four sample slots. This writes samples.syx,
// the editor's own upload of short synthesised hits (made here, no recordings: kicks, snares, hats and bass stabs,
// 22,050 Hz): SAMPLE1 a set of 16 (chops 1..16, the power-on kit's PLAY CHOP: the white keys play them), SAMPLE2..4
// one each (a snare, a hat, a stab). Each slot as the Samples tab's write() sends it (SMP_BEGIN, SMP_DATA pieces,
// SMP_END), framed by the editor's own codec (cores/fmpc3000/web/editor: proto.mjs encodeRequest, sampset.mjs
// makeSlot / composeSet, sample.mjs encodeSample).
//   node tests/fixtures/fmpc3000/make_samples.mjs        (from the FM1VST root, the submodule checked out)
import { writeFileSync } from "node:fs";
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";

const here = dirname(fileURLToPath(import.meta.url));
const ed = join(here, "..", "..", "..", "cores", "fmpc3000", "web", "editor");
const { encodeRequest, CMD, LIMITS, crc32 } = await import(join(ed, "proto.mjs"));
const S = await import(join(ed, "sample.mjs"));
const T = await import(join(ed, "sampset.mjs"));

const HZ = 22050;
let seed = 12345;
const noise = () => ((seed = (seed * 1103515245 + 12345) >>> 0) / 2 ** 31) - 1;
function make(sec, f) {
  const n = Math.round(sec * HZ), x = new Float64Array(n);
  for (let i = 0; i < n; i++) x[i] = f(i / HZ, i);
  return S.toPcm16(S.normalize(x));
}
let ph = 0;
const kick = make(0.35, (t) => { ph += 2 * Math.PI * (45 + 120 * Math.exp(-t * 30)) / HZ; return Math.sin(ph) * Math.exp(-t * 9); });
let lp = 0;
const snare = make(0.25, (t) => Math.sin(2 * Math.PI * 190 * t) * Math.exp(-t * 25) * 0.6 + noise() * Math.exp(-t * 14) * 0.7);
const hat = make(0.12, (t) => { const w = noise(); lp += (w - lp) * 0.5; return (w - lp) * Math.exp(-t * 40); });
const stab = make(0.5, (t) => [55, 110, 165].reduce((a, f, k) => a + Math.sign(Math.sin(2 * Math.PI * f * t)) / (k + 1), 0)
  * Math.exp(-t * 5) * 0.4);

const frames = [];
let seq = 0;
const req = (cmd, args) => { frames.push(encodeRequest(cmd, seq, args)); seq = (seq + 1) % 127; };
const put = (k, header, data) => {
  req(CMD.SMP_BEGIN, { slot: k, len: data.length, crc: crc32(data) });
  for (let off = 0; off < data.length; off += LIMITS.piece)
    req(CMD.SMP_DATA, { slot: k, offset: off, data: data.subarray(off, off + LIMITS.piece) });
  req(CMD.SMP_END, { slot: k, header });
};
const cut = (pcm, sec) => pcm.slice(0, Math.round(sec * HZ));
const hits = [kick, hat, snare, hat, kick, kick, snare, hat, stab, hat, snare, kick, cut(stab, 0.25), hat, snare, hat];
const names = ["KICK", "HAT", "SNARE", "HAT", "KICK", "KICK", "SNARE", "HAT", "BASS", "HAT", "SNARE", "KICK", "BASS",
  "HAT", "SNARE", "HAT"];
const set = T.composeSet(hits.map((p, i) => T.makeSlot(cut(p, 0.2), HZ, `${names[i]} ${i + 1}`.slice(0, 8))), "DEMO KIT",
  S.SLOT_MAX[0]);
put(0, set.header, set.data);
[["SNARE", snare], ["HAT", hat], ["BASS", stab]].forEach(([name, pcm], i) => {
  const s = S.encodeSample(pcm, HZ, name);
  put(i + 1, s.header, s.data);
});
const out = Buffer.concat(frames.map((f) => Buffer.from(f)));
writeFileSync(join(here, "samples.syx"), out);
console.log(`samples.syx: ${frames.length} frames, ${out.length} bytes`);
