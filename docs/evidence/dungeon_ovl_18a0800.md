# dungeon_ovl_18a0800

Selector 19 loads [0x18a0800,0x18a6800) to 0x80024000. One source TU reproduces the complete 6,092-byte code/data cohort: 15 functions, typed entry pointer, minimal alignment and natural 18-target switch table. Zero masks, zero owned raw substitution. GNU and genuine ASPSX use the same whole-TU stream with default -q -G0.

The unit is src/dungeon/spell/deamirror.c. The spell is DeaMirror, number 19 of include/shared/spell_ids.h, and the numbers follow in the code: use_magic_ball gives a ball the spell (subtype - 1) * 3 plus the place of its element, so a ball of subtype 7 casts spell 19, 20 or 21, and 19 when its element is fire. load_spell_effect_code reads module 19 - 1 of the spell effects for it, which is this bank. That subtype 7 belongs to this spell follows from these numbers only: the element and the name of that item were not read from the disc.

Weak ledger groups 160 and 166 merge under decisions 37-38; original TU boundaries are not observable. External counters retain signed and unsigned halfword views, callbacks use the shared ABI, and imported storage remains outside this TU. All reviews remain pending.

Renderer addresses 0x80045C34 and 0x800CEEFC are actual returning code entries, confirmed from retail prologues and registered callee definitions. Their former D_ address aliases become typed func_ callables; they are imported functions, never declared TU/external data allocations.

Reviewer: orchestrator-r112 (2026-10-10): membership (complete ledger group, selector receipt placement), types (typed entry pointer, member declarations reconciled into module headers) and ownership (imports bound to proven maps, no storage ownership claimed) reviewed.
