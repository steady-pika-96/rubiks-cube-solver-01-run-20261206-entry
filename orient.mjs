import { Cube, FACES } from './cube.mjs';

// Sticker positions and outward normals in a right-handed x=R, y=U, z=F frame.
const NORMAL = [[0, 1, 0], [1, 0, 0], [0, 0, 1], [0, -1, 0], [-1, 0, 0], [0, 0, -1]];
const RIGHT = [[1, 0, 0], [0, 0, -1], [1, 0, 0], [1, 0, 0], [0, 0, 1], [-1, 0, 0]];
const DOWN = [[0, 0, 1], [0, -1, 0], [0, -1, 0], [0, 0, -1], [0, -1, 0], [0, -1, 0]];
const geometry = [];
const geometryIndex = new Map();
const key = (n, p) => `${n},${p}`;
for (let face = 0; face < 6; face++) {
  for (let row = 0; row < 3; row++) for (let col = 0; col < 3; col++) {
    const n = NORMAL[face], r = RIGHT[face], d = DOWN[face];
    const p = n.map((v, k) => v + (col - 1) * r[k] + (row - 1) * d[k]);
    geometryIndex.set(key(n, p), geometry.length);
    geometry.push({ n, p });
  }
}
const multiply = (m, v) => [
  m[0] * v[0] + m[1] * v[1] + m[2] * v[2],
  m[3] * v[0] + m[4] * v[1] + m[5] * v[2],
  m[6] * v[0] + m[7] * v[1] + m[8] * v[2],
];
const faceOf = (n) => NORMAL.findIndex((v) => v[0] === n[0] && v[1] === n[1] && v[2] === n[2]);
const transpose = (m) => [m[0], m[3], m[6], m[1], m[4], m[7], m[2], m[5], m[8]];

/** Rotate the cube and recolour its centres, preserving a legal fixed-centre puzzle. */
export function orientCube(facelets, rotation) {
  const out = new Array(54);
  for (let i = 0; i < 54; i++) {
    const n = multiply(rotation, geometry[i].n), p = multiply(rotation, geometry[i].p);
    const j = geometryIndex.get(key(n, p));
    const colour = faceOf(multiply(rotation, NORMAL[FACES.indexOf(facelets[i])]));
    out[j] = FACES[colour];
  }
  return Cube.fromFacelets(out.join(''));
}

/** Translate moves made in the rotated view back to the input's frame. */
export function unorientMoves(moves, rotation) {
  const inverse = transpose(rotation);
  return moves.map((m) => faceOf(multiply(inverse, NORMAL[(m / 3) | 0])) * 3 + m % 3);
}

export const ROTATIONS = [
  [1, 0, 0, 0, 1, 0, 0, 0, 1],
  [1, 0, 0, 0, 0, 1, 0, -1, 0],
  [0, -1, 0, 1, 0, 0, 0, 0, 1],
];
const seenRotations = new Set(ROTATIONS.map((m) => m.join(',')));
for (let a = 0; a < 3; a++) for (let sa of [-1, 1]) {
  for (let b = 0; b < 3; b++) {
    if (b === a) continue;
    const c = 3 - a - b;
    const parity = (a + 1) % 3 === b ? 1 : -1;
    for (let sb of [-1, 1]) {
      const sc = sa * sb * parity;
      const m = [0, 0, 0, 0, 0, 0, 0, 0, 0];
      m[a] = sa; m[3 + b] = sb; m[6 + c] = sc;
      const key = m.join(',');
      if (!seenRotations.has(key)) { seenRotations.add(key); ROTATIONS.push(m); }
    }
  }
}
