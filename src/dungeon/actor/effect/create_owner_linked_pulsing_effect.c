#include "engine/node.h"

struct ObjectNodeHeader;
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "m2c_compat.h"
#include "shared/entity.h"
#include "shared/dungeon_moving_views.h"
#include "shared/object_links.h"
#include "dungeon/actor/effect.h"
#include "dungeon/actor.h"
#include "dungeon/level.h"
#include "dungeon/actor/spell_resource_ids_g01008.h"

#include "dungeon/data.h"
#include "shared/direction.h"

/* Creates the reflected cast of a mirroring target: a pulse facing back that casts the active spell. Returns NULL if
 * it fails. */
void *create_reflected_spell_effect(ObjectPosition *spawn_pos, ActorRecord *source_state, ActorRecord *owner) {
    u16 object_flags;
    s32 global_flags;
    SpriteFrameState *map_data;
    OwnerLinkedPulseBody *object_state;
    ObjectPosition *position;
    ObjectNodeHeader *object;
    SpriteFrameState *owner_map;

    object = allocate_flagged_object_node(NODE_ANIMATION | NODE_SPRITE);
    if (object != NULL) {
        object->update_callback = &update_owner_linked_pulsing_effect;
        register_node(object, project_sprite_chain);
        position = object->position;
        position->x.w.i = spawn_pos->x.w.i;
        position->y.w.i = spawn_pos->y.w.i;
        position->z.w.i = spawn_pos->z.w.i;
        map_data = object->sprite;
        map_data->source = &pulsing_effect_sprite_source;
        map_data->flags = map_data->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        map_data->tile_x = position->x.w.i >> TILE_SHIFT;
        map_data->tile_y = position->y.w.i >> TILE_SHIFT;
        object_state = NODE_BODY(object);
        object_state->scale_ticks = 0x10;
        object_state->ability.id = active_spell_parameters[0];
        object_state->ability.effective_level = active_spell_parameters[1];
        object_state->owner = owner;
        owner_map = NODE_HEADER(owner)->sprite;
        object_state->owner_tile_x = owner_map->tile_x;
        object_state->owner_tile_y = owner_map->tile_y;
        object_state->ground_height = source_state->creature.ground_height;
        object_state->species = 0xFF;
        object_state->property_flags = source_state->creature.property_flags;
        object_state->state_flags = source_state->creature.state_flags;
        object_state->facing = owner->creature.facing - ANGLE_HALF_TURN;
        object_state->start_z.v = spawn_pos->z.v;
        /* The pulse body stands in for the casting actor: its id, flags, facing and links lie where the spell reads them. */
        if (create_actor_spell_effect((ActorRecord *)object_state, &object_state->ability, 0, &object_state->action_flags) == 0) {
            object_flags = object->flags | NODE_REMOVE;
            global_flags = object_flag_block.flags | OBJECT_REMOVE_PENDING;
            object->flags = object_flags;
            object_flag_block.flags = global_flags;
            return NULL;
        }
        insert_node_before_primary_actor(object);
        g_dungeon_status.activity_counts.parts.pending_action_count++;
    }
    return object;
}
