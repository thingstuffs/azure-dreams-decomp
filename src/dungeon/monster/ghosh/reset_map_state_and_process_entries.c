#include "dungeon/level/unlink_entity_node_api.h"
#include "shared/game_state.h"
#include "common.h"
#include "dungeon/monster/ghosh.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/entity.h"
#include "shared/dungeon_status.h"
#include "dungeon/item.h"
#include "dungeon/data.h"

/* Sparse views for fields not covered by the existing record types. */
typedef struct {
    u8 pad_00[0xC];
    u8 *field_0C;
} ActiveObjectFieldView_81326794;

typedef struct {
    u8 pad_00[0x2A];
    u16 field_2A;
} MapDataFieldView_81326794;

typedef struct {
    u8 pad_00[0x10];
    u32 field_10;
} EntryFieldView_81326794;


extern void clear_actor_action_markers(u8 *state);

extern s8 spell_effect_selector_cache;
extern s32 D_801748C8[];
extern u8 *D_801749E0[];

/* Reset map state, update coordinate lookup values, and process both active entries. */
void reset_map_state_and_process_entries(void) {
    u16 coord_aux;
    s16 entry_slot;
    u16 coord_result;
    u16 lookup_key;
    SpriteFrameState *map_object;
    ObjectNodeHeader *active_object;
    MapDataFieldView_81326794 *map_data;
    u8 *entry;
    GameState *sys_work;

    entry_slot = 0;
    sys_work = GAME_STATE;
    {
        void *body = ghosh_actor_node + 1;
        ActorRecord *actor = body;
        actor->unk_B0.bytes[2] = 1;
    }
    sys_work->log.head.cursor = 0;
    sys_work->log.head.repeat = 0;
    sys_work->log.head.length = 0;
    g_dungeon_status.activity_counts.parts.pending_action_count -= 1;
    active_object = ghosh_actor_node;
    sys_work->log.head.flags = (sys_work->log.head.flags | 9) & 0xFFEF;
    lookup_key = actor_direction_dispatch_key;
    sys_work->log.data = (u8 *)(unsigned long)(u32)D_801748C8[(lookup_key >> 9) & 7];
    map_object = active_object->sprite;
    spell_effect_selector_cache = -1;
    map_data = NODE_BODY(active_object);
    coord_result = get_rounded_facing_and_rounding_flag(map_object->tile_x, map_object->tile_y,
                           reference_tile_object.tile_position.parts.tile_x, reference_tile_object.tile_position.parts.tile_y, &coord_aux);
    map_data->field_2A = coord_result;
    ghosh_script_repeat_count = 0;
    ghosh_script_cursor = D_801749E0[(coord_result >> 9) & 7];

    for (entry_slot = 0; entry_slot < 2; entry_slot++) {
        entry = (&dungeon_actor_ring_anchor->unk_AC.address)[entry_slot];
        if (entry != 0) {
            clear_actor_action_markers(entry);
            unlink_entity_node((&dungeon_actor_ring_anchor->unk_AC.address)[entry_slot]);
            entry = (&dungeon_actor_ring_anchor->unk_AC.address)[entry_slot];
            entry -= 0x20;
            ((EntryFieldView_81326794 *)entry)->field_10 |= 0x80000000;
        }
    }

}
