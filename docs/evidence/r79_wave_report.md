# Round 79 wave record (restart plan, continued autonomously 2026-09-28/29)

Plan: docs/RESTART_PLAN_20260927.md (not published). Previous round: evidence/r78_wave1_report.md.

## Start (2026-09-28 23:37Z)

- Start commit `9d2eb009` (agent A b11 + phase-10 type sample committed; 2,787 pin sites in 735 rows).
- In flight at start: type consolidation phase 10 full apply (286 rows; holds the landing lock, so lane landings queue
  behind it). Wave rows exclude its manifest (evidence from a private lane (not published)).
- Meters: the agent client weekly 21% used (last rollout read 16:16Z; nothing ran between then and launch, so it stands as the
  launch value), resets 2026-10-03 23:05Z. agent G: no numeric meter. the agent: no meter available.
- Pool (served.py --strong-kit, current text): 674 rows / 2,531 pins not served by a strong lane at their current
  text; never served: 334 rows / 641 pins (1-2: 273/361, 3-7: 60/272, 8+: 1/8); older-text 8+: 81 rows / 1,111 pins.

| lane | model | rows (pins) | shape | cap |
|---|---|---|---|---|
| a round-79 lane | agent A xhigh | 819B3414 (35), 818F2800 (32) | big-row continuation (a round-70 lane prior), fresh_eyes + spill + near_miss | 750k / 90 min |
| a round-79 lane | agent A xhigh | 800CDFD8 (30), 818CFB74 (30) | same | 750k / 90 min |
| a round-79 lane | agent A xhigh | 807B0B3C (27), 80DB9000 (27) | same | 750k / 90 min |
| a round-79 lane | Agent agent D | 81008664 (22), 81905FD0 (22) | big-row continuation (a round-70 lane prior) | 150 tool-call checkpoint |
| a round-79 lane | Agent agent E (owner: agent E 5.5 may be live) | 8009F018, w_80052A90 (7), 80092824, 807B040C, 80EB751C (6) | never-served 3-7 pack, same shape as agent D w-lanes (baseline 2.8 pins/lane) | 150 tool-call checkpoint |
| a round-79 lane | agent G (flash-high) | 5 never-served 2-pin dungeon rows | 1-2 known shapes | 90 min |

## Decisions taken (owner delegated)

- **F0 discarded clamps: rejected** under charter rule 3 (dead assignments between statements); open item closed as
  decided. Reopen only with a real consumer for the three colour reads.
- agent E probe: one lane only, model ID quoted in its report; scale only if it reports agent E 5.5 AND pays at or
  above the agent D fresh 3-7 baseline (2.8 pins/lane) on a second lane.

## Results (lanes ended 2026-09-29 00:16Z)

| lane | model (quoted) | rows | staged (pins) | measured tokens | minutes |
|---|---|---|---|---:|---:|
| a round-79 lane | agent A xhigh | 819B3414, 818F2800 | 35->34, 32->31 | 233,353 C | 21 |
| a round-79 lane | agent A xhigh | 800CDFD8, 818CFB74 | 30->29, 30->29 | 312,651 C | 30 |
| a round-79 lane | agent A xhigh | 807B0B3C, 80DB9000 | 27->26, 27->24 | 319,531 C | 39 |
| a round-79 lane | agent D | 81008664, 81905FD0 | **22->10**, 22 open | 293,995 A (87 tool uses) | 30 |
| a round-79 lane | agent G (flash-high) | 5 never 2-pin rows | 0 | unmetered | 30 |
| a round-79 lane | agent E (NOT 5.5) | 5 never-served 3-7 rows | stopped at ~2 min | - | 2 |

C = the agent client uncached+output, A = Agent-tool figure (final-context lower bound): different units, not ranked.
the agent client weekly meter 21% -> 24% over the three agent A lanes (~866k C-tokens, 8 pins): ~2.7 pins per 1%, half of
round 78's big-row rate. These six rows were the top of the pool BECAUSE they had resisted agent A since r70 (41 ->
35 pins over several lanes); an automated agent's 1-3 pin partials on them are consistent with that. agent D on an r70 row of the
same class removed 12 by overturning the r70 lane's scaffolding (volatile entity param + `locals` stack struct +
`$8` carrier + `attempts -= 1/+= 1` pairs = reload of spilled pseudos, loop.c hoists and reorg's add-undo; one
keep relocated, still counted). Census: the volatile-param form is unique to that row; its general form is the
known spill-register family (61 rows still carry `$8`/`$9`/`$10`/`$12` pins).

**Improvement adopted / next test:** for rows first reduced by r70 agent A lanes and now plateaued under agent A,
route the next serve to agent D fresh-eyes (tier change, prior-scaffolding audit) rather than a further agent A
continuation; the prebuilt a round-79 lane are this same class - on pickup, either launch them as agent D lanes
(rebuild with --tier agent D) or keep one as agent A to test the claim. One observation, not a controlled result.
agent G 0/5 on never 2-pin rows (after 3/5 lanes paid in r78 on easier rows): pause agent G pin lanes on this
pool until a known-shape family pack exists.

## End (2026-09-29 ~04:00Z)

Pins 2,787 / 735 -> **2,762 / 735** (-25, all removals landed through the lander with window + SLUS gates;
no newly pin-free rows; no census reclassification). Phase-10 types (286 rows) landed pin-neutral.
Landing incident: the b3 landing spun 2h+ in the cascade's t2_pins on dungeon/func_807B0B3C - three pins inside a
macro expansion (FINISH_GLOBAL_TABLE) are not erasable, the unchanged text verified exact and held the loop index.
Fixed in 6c78cac0 (t2_pins; same guard in t16/t16b/t18); the killed sweep's rows were re-swept by the fixed code.
Adopted improvement: that fix (enforced in code). Workflow: see routing note above (r70-plateaued big rows -> agent D).
