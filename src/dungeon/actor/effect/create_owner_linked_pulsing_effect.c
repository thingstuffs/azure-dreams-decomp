#include "engine/node.h"

struct ObjectNodeHeader;
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "m2c_compat.h"
#include "records/Rec_D_800287A4.h"
#include "shared/entity.h"
#include "shared/dungeon_moving_views.h"
#include "shared/object_links.h"
#include "dungeon/actor/effect.h"
#include "dungeon/actor.h"
#include "dungeon/level.h"

typedef struct S_800CB82C_4 {
    u8 pad_00[0x8];
    u8 unk_08;
    u8 unk_09;
    u8 pad_0A[0x9];
    u8 unk_13;
    s32 unk_14;
    u8 pad_18[0x4];
    s32 unk_1C;
    u8 pad_20[0xA];
    s16 unk_2A;
    u8 pad_2C[0x34];
    void * unk_60;
    u8 pad_64[0xE];
    u8 unk_72;
    u8 unk_73;
    u8 pad_74[0x14];
    u16 unk_88;
    u8 pad_8A[0x6];
    s32 unk_90;
} S_800CB82C_4;

typedef struct S_800CB82C_5 {
    u8 pad_00[0x1];
    u8 unk_01;
} S_800CB82C_5;   /* &D_800E3CC8 in create_owner_linked_pulsing_effect */

   /* the 0x14 bytes before arg2 in create_owner_linked_pulsing_effect, addressed as arg2[-1] */

/* cfail-repair: tf7-phase1-cache-v3 */
extern M2C_UNK pulsing_effect_sprite_source;
extern u8 active_spell_parameters;

/* Create and register an object using the spawn position, source state, and owner. */
void *create_owner_linked_pulsing_effect(ObjectPosition *spawn_pos_arg, ActorRecord *source_state, void *owner) {
    ObjectPosition *spawn_pos = spawn_pos_arg;
    u16 object_flags;
    s32 global_flags;
    SpriteFrameState *map_data;
    S_800CB82C_4 *object_state;
    ObjectPosition *position;
    ObjectNodeHeader *object;
    SpriteFrameState *owner_map;
    u16 object_count;

    object = allocate_flagged_object_node(0x102);
    if (object != NULL) {
        object->update_callback = &update_owner_linked_pulsing_effect;
        register_node(object, project_sprite_chain);
        position = object->position;
        position->x.w.i = (u16) spawn_pos->x.unsigned_parts.integer;
        position->y.w.i = (u16) spawn_pos->y.unsigned_parts.integer;
        position->z.w.i = (u16) spawn_pos->z.unsigned_parts.integer;
        map_data = object->sprite;
        map_data->source = &pulsing_effect_sprite_source;
        map_data->flags = (u16) (map_data->flags | 0xC);
        map_data->tile_x = (s8) ((u16) position->x.w.i >> 6);
        map_data->tile_y = (s8) ((u16) position->y.w.i >> 6);
        object_state = NODE_BODY(object);
        (*(s16 *)((u8 *)object_state + 0x96)) = 0x10;
        object_state->unk_08 = (u8) active_spell_parameters;
        object_state->unk_09 = (u8) ((S_800CB82C_5 *)(&active_spell_parameters))->unk_01;
        object_state->unk_60 = owner;
        owner_map = ((SpriteLinkPrefixView *)owner)[-1].sprite;
        object_state->unk_72 = (u8) owner_map->tile_x;
        object_state->unk_73 = (u8) owner_map->tile_y;
        object_state->unk_88 = source_state->ground_height;
        object_state->unk_13 = 0xFF;
        object_state->unk_14 = (s32) source_state->flags14;
        object_state->unk_1C = source_state->flags1C;
        object_state->unk_2A = (s16) (((Rec_D_800287A4 *)owner)->unk_2A - 0x800);
        object_state->unk_90 = (s32) spawn_pos->z.v;
        if (create_actor_spell_effect(object_state, ((void *)object) + 0x28, 0, ((void *)object) + 0xB8) == 0) {
            object_flags = object->flags | 0x8000;
            global_flags = object_flag_block.flags | OBJECT_REMOVE_PENDING;
            object->flags = object_flags;
            object_flag_block.flags = global_flags;
            return NULL;
        }
        insert_node_before_primary_actor(object);
        object_count = ((u16)g_dungeon_status.activity_counts.parts.pending_action_count);
        object_count = (u16) (object_count + 1);
        g_dungeon_status.activity_counts.parts.pending_action_count = object_count;
    }
    return object;
}
