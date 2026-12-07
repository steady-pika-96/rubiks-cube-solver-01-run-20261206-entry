import { mkdirSync, readdirSync, readFileSync, writeFileSync } from 'node:fs';
import { join } from 'node:path';
import { spawnSync } from 'node:child_process';
import { fileURLToPath } from 'node:url';
import { Cube, moveName } from './cube.mjs';
import { ROTATIONS, orientCube, unorientMoves } from './orient.mjs';
import { initTables, solve } from './twophase.mjs';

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
let answers = [];
try {
  const run = spawnSync(fileURLToPath(new URL('./best/solver', import.meta.url)), {
    input: lines.join('\n') + '\n', encoding: 'utf8', maxBuffer: 1024 * 1024,
  });
  if (run.status === 0 && typeof run.stdout === 'string') answers = run.stdout.trim().split('\n');
  else console.error(`native solver unavailable: ${run.status} ${run.signal} ${run.error ?? ''}`);
} catch (error) {
  console.error(`native solver unavailable: ${error}`);
}
if (answers.length !== ids.length) {
  console.error('native solver returned no complete answer set; using JavaScript fallback');
  answers = [];
}
for (let i = 0; i < ids.length; i++) {
  let moves = null;
  let nodes = 0;
  let viewIndex = -1;
  if (answers.length !== 0) try {
    const fields = answers[i].split(' ').map(Number);
    const length = fields[1];
    viewIndex = fields[0];
    if (!Number.isInteger(viewIndex) || !views[viewIndex] || !Number.isInteger(length) || fields.length !== length + 3) throw new Error('malformed answer');
    const view = views[viewIndex];
    moves = unorientMoves(fields.slice(3), view.rotation);
    if (view.inverse) moves = moves.reverse().map((m) => ((m / 3) | 0) * 3 + (m % 3 === 1 ? 1 : 2 - m % 3));
    if (moves.length !== length || !originals[i].clone().apply(moves).isSolved()) throw new Error('invalid solution');
    nodes = fields[2];
  } catch (error) {
    console.error(`${ids[i]}: bad native answer (${error}); using JavaScript fallback`);
    moves = null;
  }
  if (moves === null) {
    initTables();
    moves = solve(originals[i], { maxLength: 22, first: true }).moves;
    if (moves === null || !originals[i].clone().apply(moves).isSolved()) throw new Error(`${ids[i]}: fallback failed`);
  }
  mkdirSync(join(output, ids[i]), { recursive: true });
  writeFileSync(join(output, ids[i], 'solution.txt'), moves.map(moveName).join(' ') + '\n');
  console.error(`${ids[i]}: ${moves.length} moves${viewIndex < 0 ? ', JavaScript fallback' : `, view ${viewIndex}, ${nodes} nodes`}`);
}
