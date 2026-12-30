# Town: prices, buildings and events

[Mechanics index](README.md) · [Town source map](../town.md) · [Items](items.md)

## Shops and prices

Verified by reading
[`compute_item_value`](../../../src/engine/item/calc_item_value.c),
[`get_item_buy_money`, `get_item_sell_money`](../../../src/engine/item/calc_item_value.c)
and [`populate_shop_item_rows`](../../../src/town/shop/item/populate_shop_item_rows.c).
The category and subtype select the item's pricing record. Buy and sell
values are **separate** record halfwords, rather than one fixed sell/buy ratio:

```text
category = itemCategoryTable[item.kind]
record = category.records.full[item.subtype]
multiplier = item_value_multipliers[category.multiplier_index]
buy  = record.base_buy_price * multiplier
sell = record.base_sell_price * multiplier
if category.adjust_price exists:
    value = category.adjust_price(value, item, category, record)
```

The callback can adjust the selected value using the item and its definition.
This formula does not establish one uniform charge, enhancement or curse
multiplier for every category. The shop display builds up to five entries
per page and chooses buy values in mode zero, sell values otherwise, only
when the entry passes its price-display eligibility check. A complete stock
and category-callback price catalog requires reading those data bindings too.

Verified by reading
[`has_money_at_least`](../../../src/town/scene/pool/has_money_at_least.c),
[`has_money_for_progress_step`](../../../src/town/scene/common/has_money_for_progress_step.c)
and [`subtract_money`](../../../src/town/scene/pool/subtract_money.c).
Ordinary wallet checks compare the town state's +0x2d5c word against an
unsigned amount; the subtraction helper directly subtracts its argument and
does not itself clamp or check affordability. [`process_goods_and_charge_price`](../../../src/town/scene/general_store/hooks/process_goods_and_charge_price.c)
subtracts `scene_price` from the same wallet; the `scene_charge` helpers look up a
price, keep it and give it back, and leave the wallet alone. Callers must supply the
matching check before charging. Another helper and dialogue selector read
+0x2d68; that separate counter should not automatically be labeled the wallet.

## Building eligibility

Verified by reading
[`CheckBuildBuildingLand`](../../../src/town/map/check_build_building_land.c)
and [`CheckBuildBuildingLandNo`](../../../src/town/map/check_build_building_land_no.c).
These functions first require the resident progress bit named by the
building record's +8 halfword. They then test the building's kind:

| Building-record kind | Checked land condition |
| --- | --- |
| 1 | Among 33 slots, dimensions match record bytes +4/+5; current first ID is at least `0x2d` and not `0x30`; second ID is zero. An existing occurrence of this building rejects it. |
| 4 or 8 | Record byte +6 is nonzero; a slot's first ID equals it and second ID differs from the requested building. |
| 16 | Record byte +6 is nonzero and matches the first ID of slot 33 (the hut), whose second ID differs from the requested building. The list helper then lists slot `0x0b` (Koh's home) and returns 1. |
| Other tested/default kinds | No eligible land returned by these helpers. |

The first helper answers whether a match exists; the second collects eligible
slot indices. These are availability/placement predicates. Their source alone
does not supply every building's name, construction price, prerequisite story
scene or completion delay.

## Pending building changes

Verified by reading
[`BuildLandBuilding`](../../../src/town/map/build_land_building.c)
and [`apply_building_pending_updates`](../../../src/town/map/apply_building_pending_updates.c).
The setter writes selected codes into pending second bytes of slot pairs.
Codes 1..3 use the ordinary selected pair, codes 37..41 use a special pair,
and other codes also enter the list of the two newest orders.
The application helper scans 34 pairs, copies each nonzero pending byte into
the current byte and clears the pending byte. It then copies the two newest
orders to the two newest finished buildings. This proves a staged state update, not an independent
real-time building timer or an automatic money deduction in the setter.

## The tower door is the clock of the town

Verified by reading [`into_dn_door_jobs` and `start_door_entry_or_wait`](../../../src/town/map/door/entry_and_transitions.c).
Nothing in the town waits for hours or nights. When Koh goes through the tower door,
flags that hold for one visit are cleared, ordered buildings are finished, and flags
that wait for "another day" are passed on. One floor and back is enough. The door opens
only while Koh carries fewer than six things.

## How a scene is chosen

Verified by reading
[`find_first_eligible_entry`](../../../src/town/scene/library_of_scenes/find_first_eligible_entry.c)
and [`apply_choice_flag_if_unblocked`](../../../src/town/scene/library_of_scenes/apply_choice_flag_if_unblocked.c).
Each person or group of persons of a place has a list of scenes in a fixed order. When the place is built,
the game goes down the list, steps over every scene that is marked as done or whose
own test says that it is over, and plays the first one that is left. So

- a story cannot jump: Koh is always in the first scene that is not over;
- the next scene is chosen only when the room is built again, so go out and
  come in;
- a talk ends a scene at once, in some scenes only the talk with one certain person, or it never does and
  something else is needed: an answer, a thing in the hands, a deeper floor, a building,
  a trip to the tower.

No scene in use asks Koh to talk to everybody. Not every step needs a trip
either. When Koh agrees to Cherrl's wish to become a nurse, Cherrl stands in the hospital
already on the same trip. This was watched in a PC build made from this source, not on a
console or in an emulator, with the earlier steps of the story set by hand.

## Events are ordered state/flag decisions

Verified by reading
[`select_next_dialogue_line`](../../../src/town/scene/player_home/dialogue/select_next_dialogue_line.c)
alongside [`script_symbols.h`](../../../include/script_symbols.h)
and [`TownEventState`](../../../include/shared/town_event_state.h).
The selector checks branches in order and returns the first matching text
pointer. It also sets some one-time flags as it selects lines. Examples:

- It records the initial home dialogue flag, then uses state queries to gate
  later invitation branches.
- With its outer conditions satisfied, a progress query at least 5 and an
  unfinished named scene test can select a windmill invitation, with a
  separate first-invitation flag.
- Pool invitation flags and scene completion are checked before the later
  +0x2d68 counter branches at 10000 and 20000.
- Temple invitation tests combine another state callback with building-slot
  IDs. Further dialogue depends on several `TownEventState` bytes and the
  enabled-record count. A final bread-given flag selects another fallback.

The invitation labels are **inferred from the existing symbolic flag names**;
the C establishes the predicate order and one-time writes. These examples
are not a complete event walkthrough or proof that a counter threshold alone
unlocks a building. Follow the town guide's scene/script route to connect a
predicate to its invoking event and the resulting state changes.

[`build_current_event_entry_list`](../../../src/town/map/build_current_event_entry_list.c)
selects a null-terminated list of one or three entries based on the current
event code, while
[`request_town_run_with_toggled_flag`](../../../src/town/map/request_town_run_with_toggled_flag.c)
requests scene code `0x16` with a toggled selector bit. These are concrete
examples of event plumbing separate from story prerequisites. No town-specific
bug is asserted here without an entry and supporting source in the current
[bug catalog](../../BUGS.md).
