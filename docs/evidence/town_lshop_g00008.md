# Lshop.



5 functions (foff 0x2AE514-0x2AE9C4) of one original translation unit. Original-file evidence: proven (string literals) - group G00008 - J1:town/image_2ab800#g0176, J1:town/image_3ef000#g0101, J1:town/ll34_400000_80016000#g0030, J1:town/ll34_51e000_80016000#g0057, J1:town/ll34_581000_80016000#g0013, J1:town/ll34_594800_80016000#g0051, J1:town/ll34_5ff000_80016000#g0033, J1:town/ll34_617000_80016000#g0038 (+2 more).

Definitions retain retail order; declarations are reconciled in `include/town/scene/common/carried_item_list.h` to one true prototype, with explicit caller/data-view casts and parameter or live-argument corrections where required (decision 72(d)), preserving object bytes and relocations (proved by tools/tu/tu_merge.py). String literals stay retail imports until the whole TU and its pool extent are recovered (decision 72(f)).
