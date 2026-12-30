# Shop state initialization (G00599).



4 functions (foff 0x30994-0x30BAC) of one original translation unit. Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800B0888, CL:town/func_800B0994, CL:town/func_800B09E8, CL:town/func_800B0B44.

Definitions retain retail order; declarations are reconciled in `include/town/shop/shop_menu_lifecycle_and_script_state.h` to one true prototype, with explicit caller/data-view casts and parameter or live-argument corrections where required (decision 72(d)), preserving object bytes and relocations (proved by tools/tu/tu_merge.py). String literals stay retail imports until the whole TU and its pool extent are recovered (decision 72(f)).
