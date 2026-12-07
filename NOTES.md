# Solver notes

Baseline (kit two-phase, first <=22): lengths 22,22,22,22,20,22,22,22,22,21; score 585405; direct run 2.139 s on this host.

Iteration 1: one-view 300,000-node continued search, with baseline fallback. Lengths 22,20,22,22,19,22,22,22,20,21; score 605549; 2.431 s. The small budget often expired before any solution.

Iteration 2: baseline fallback plus three whole-cube orientations, inverse views, and 10,000,000 continuation nodes per view. Lengths 19,20,19,19,19,19,20,18,20,16; score 711462; official process grade 9.2/8.8 s (direct 9.9 s), deterministic.

Iteration 3: direct-to-18 continuation cap regressed badly (22,22,22,22,20,22,22,18,22,16; 9.5 s); reverted. Progressive shortening is important to search ordering.

Iteration 4: 20,000,000 nodes/view gave 19,20,19,19,19,19,20,18,19,16; score 716324; 17.3 s. Only i009 improved, so reverted to 10M for search-order tests.

Iteration 5: longest admissible phase-2 depth first in continuation searches. Practice lengths stayed 19,20,19,19,19,19,20,18,20,16 (711462); direct run 8.3 s versus 8.8-9.9 s before. Kept in the six-view/10M snapshot. A separate 48-view/2M test regressed to 19,20,20,19,19,19,20,19,20,16 in 14.4 s and was reverted. Random-set validation is still pending for these historical iterations.

Iteration 6: adaptive two-pass search over all 48 views: fast first solutions to rank views, then deeper continuation searches only for competitive views. Practice lengths 19,20,19,19,19,19,20,18,19,16; score 716323; official process grade 14.314/14.173 s (direct 14.762 s), deterministic. Random 100: mean 18.24, mean score 738564, 50 over 18, worst set 14.445 s. Kept as the new best snapshot.

Iteration 7: worst-cube-first global scheduling, 15M/1.5M deep budgets and an 18-move stop for initially hard cubes. Practice stayed at 19,20,19,19,19,19,20,18,19 but i010 regressed 16 to 18 (701571), 17.353 s. Random 100: mean 18.32, mean score 732403, worst set 16.513 s. Reverted the early stop and increased budget.

Iteration 8: capped phase-1 enumeration at depth 12. Practice outputs and node counts were identical to iteration 6 (716323, 13.903 s), so deeper enumeration beyond 12 was not being reached; kept the harmless bound.

Iteration 9: added a 4.48M-state twist*flip phase-1 pruning table (0.872 s generation). Practice lengths and score stayed 716323, 17.010 s, with fewer nodes. Random 100 improved from mean 18.24 to 18.10 and score 738564 to 746454; worst set 17.505 s. Kept tentatively.

Iteration 10: exact bidirectional BFS post-processing of every 4-8 move window. Practice remained 716323 (16.161 s). Random 100: mean 18.09, score 747023, worst set 17.255 s; one additional 19 to 18 improvement. Kept.

Iteration 11: recovered the sealed kit under /tmp/opencode and audited the interrupted experiments. Current main.ts executes best/solver and has a validated JavaScript fallback. Clean read-only practice: 716323, 11.954 s; direct practice 10.797 s. Fresh deterministic random 100: mean 18.49, score 738550, worst set 12.172 s. Earlier unlogged deep-search trials reached 721855 safely and 727549 at 25-32 s, but were not promoted without fresh random-set and safety measurements. The 722018 root binary was also rejected (36-46 s).
