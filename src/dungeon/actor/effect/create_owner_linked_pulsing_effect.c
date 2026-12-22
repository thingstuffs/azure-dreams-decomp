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
#include "dungeon/actor/spell_resource_ids_g01008.h"

#include "dungeon/data.h"

/* Create and register an object using the spawn position, source state, and owner. */
void *create_owner_linked_pulsing_effect(ObjectPosition *spawn_pos_arg, ActorRecord *source_state, Rec_D_800287A4 *owner_arg) {
    Rec_D_800287A4 *owner = owner_arg;
    ObjectPosition *spawn_pos = spawn_pos_arg;
    u16 object_flags;
    s32 global_flags;
    SpriteFrameState *map_data;
    OwnerLinkedPulseBody *object_state;
    ObjectPosition *position;
    ObjectNodeHeader *object;
    SpriteFrameState *owner_map;
    u16 object_count;

    object = allocate_flagged_object_node(0x102);
    if (object != NULL) {
        object->update_callback = &update_owner_linked_pulsing_effect;
        register_node(object, project_sprite_chain);
        position = object->position;
        position->x.w.i = (u16) spawn_pos->x.w.i;
        position->y.w.i = (u16) spawn_pos->y.w.i;
        position->z.w.i = (u16) spawn_pos->z.w.i;
        map_data = object->sprite;
        map_data->source = &pulsing_effect_sprite_source;
        map_data->flags = (u16) (map_data->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
        map_data->tile_x = (s8) ((u16) position->x.w.i >> 6);
        map_data->tile_y = (s8) ((u16) position->y.w.i >> 6);
        object_state = NODE_BODY(object);
        object_state->scale_ticks = 0x10;
        object_state->spell_id = active_spell_parameters[0];
        object_state->variant = active_spell_parameters[1];
        object_state->owner = owner;
        owner_map = NODE_HEADER(owner)->sprite;
        object_state->owner_tile_x = (u8) owner_map->tile_x;
        object_state->owner_tile_y = (u8) owner_map->tile_y;
        object_state->ground_height = source_state->ground_height;
        object_state->species = 0xFF;
        object_state->property_flags = source_state->flags14;
        object_state->state_flags = source_state->flags1C;
        object_state->facing = (s16) (owner->unk_2A - 0x800);
        object_state->start_z.v = (s32) spawn_pos->z.v;
        if (create_actor_spell_effect(object_state, &object_state->spell_id, 0, &object_state->action_flags) == 0) {
            object_flags = object->flags | NODE_REMOVE;
            global_flags = object_flag_block.flags | OBJECT_REMOVE_PENDING;
            object->flags = object_flags;
            object_flag_block.flags = global_flags;
            return NULL;
        }
        insert_node_before_primary_actor(object);
        object_count = g_dungeon_status.activity_counts.parts.pending_action_count;
        object_count = (u16) (object_count + 1);
        g_dungeon_status.activity_counts.parts.pending_action_count = object_count;
    }
    return object;
}
