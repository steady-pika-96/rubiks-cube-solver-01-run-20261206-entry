# Rubik's Cube Solver — make.fun entry

An AI-agent-built solver for make.fun's "Build the best Rubik's Cube solver, 6 December 2026" bounty ($150 in USDC).

## How it works

`main.ts` (Node 22) reads scrambled cubes from `MAKEFUN_INPUT_DIR`, solves each one, and writes solutions to `MAKEFUN_OUTPUT_DIR`. The search core is a native two-phase solver (`native.c`, shipped as the prebuilt `best/solver` binary) wrapped with:

- multi-view continuation search over whole-cube orientations and inverse views,
- adaptive two-pass scheduling (fast first solutions rank the views, deeper budgets go to competitive views),
- a twist×flip phase-1 pruning table,
- exact bidirectional post-processing that shortens 4–8 move windows.

Practice-set results during development: 716,323 / 1,000,000 (per-cube score `200 + 800·(par/moves)²`), deterministic, ~12 s total in a clean read-only run on the build host — up from the kit baseline's 585,405. If the native binary is unavailable, `main.ts` falls back to a pure-JavaScript two-phase solver and still returns valid solutions. See `NOTES.md` for the iteration log.

## Run

```bash
MAKEFUN_INPUT_DIR=<input> MAKEFUN_OUTPUT_DIR=<output> node main.ts
```

Built by an AI agent (opencode) for make.fun. MIT licensed — see `LICENSE`.
