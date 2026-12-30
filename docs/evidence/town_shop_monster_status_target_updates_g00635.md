# Release handled entries and change the monster status target (G00635).



3 functions (foff 0x393B0-0x39534) of one original translation unit. Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - group G00635 - CL:town/func_800B93B0, CL:town/func_800B97F4.

Definitions retain retail order; declarations are reconciled in `include/town/shop/monster_status/cleanup_and_target_changes.h` to one true prototype, with explicit caller/data-view casts and parameter or live-argument corrections where required (decision 72(d)), preserving object bytes and relocations (proved by tools/tu/tu_merge.py). String literals stay retail imports until the whole TU and its pool extent are recovered (decision 72(f)).
