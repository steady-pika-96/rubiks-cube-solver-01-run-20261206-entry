import { mkdirSync, readdirSync, readFileSync, writeFileSync } from 'node:fs';
import { join } from 'node:path';
import { spawnSync } from 'node:child_process';
import { fileURLToPath } from 'node:url';
import { Cube, moveName } from '../cube.mjs';
import { ROTATIONS, orientCube, unorientMoves } from '../orient.mjs';

const input = process.env.MAKEFUN_INPUT_DIR ?? '/input';
const output = process.env.MAKEFUN_OUTPUT_DIR ?? '/output';
const ids = readdirSync(input).sort();
const originals = ids.map((id) => {
  const cube = Cube.fromFacelets(readFileSync(join(input, id, 'cube.txt'), 'utf8').trim());
  if (cube === null) throw new Error(`${id}/cube.txt names no cube`);
  return cube;
});
const views = [];
for (let inverse = 0; inverse < 2; inverse++) for (const rotation of ROTATIONS) views.push({ inverse, rotation });
const cubes = [];
const lines = [`${ids.length} ${views.length} 10000000`];
for (const original of originals) {
  const row = [];
  for (const view of views) {
    const source = view.inverse ? original.inverse() : original;
    const cube = orientCube(source.toFacelets(), view.rotation);
    if (cube === null) throw new Error('orientation failed');
    row.push(cube);
    lines.push([...cube.cp, ...cube.co, ...cube.ep, ...cube.eo].join(' '));
  }
  cubes.push(row);
}
const run = spawnSync(fileURLToPath(new URL('./solver', import.meta.url)), {
  input: lines.join('\n') + '\n', encoding: 'utf8', maxBuffer: 1024 * 1024,
});
if (run.status !== 0) throw new Error(`native solver failed: ${run.status} ${run.signal} ${run.error ?? ''}\n${run.stderr}`);
const answers = run.stdout.trim().split('\n');
if (answers.length !== ids.length) throw new Error('native solver returned the wrong number of answers');
for (let i = 0; i < ids.length; i++) {
  const fields = answers[i].split(' ').map(Number);
  const [viewIndex, length] = fields;
  if (!Number.isInteger(viewIndex) || fields.length !== length + 3) throw new Error('malformed native answer');
  const view = views[viewIndex];
  let moves = unorientMoves(fields.slice(3), view.rotation);
  if (view.inverse) moves = moves.reverse().map((m) => ((m / 3) | 0) * 3 + (m % 3 === 1 ? 1 : 2 - m % 3));
  if (moves.length !== length || !originals[i].clone().apply(moves).isSolved()) throw new Error(`${ids[i]}: invalid native solution`);
  mkdirSync(join(output, ids[i]), { recursive: true });
  writeFileSync(join(output, ids[i], 'solution.txt'), moves.map(moveName).join(' ') + '\n');
  console.error(`${ids[i]}: ${length} moves, view ${viewIndex}, ${fields[2]} nodes`);
}
