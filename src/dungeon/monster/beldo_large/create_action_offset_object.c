#include "shared/entity.h"
#include "dungeon/monster/beldo_large_data.h"
#include "common.h"
#include "dungeon/monster/beldo_large.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_moving_views.h"
#include "engine/node/allocation.h"
#include "engine/node.h"
#include "shared/direction.h"
#include "dungeon/level/movement_limits.h"





/* Creates and initializes an object offset in its owner's facing direction. */
void create_scripted_sword_equip_sprite(void) {
    s32 owner_x;
    s32 owner_y;
    s32 tile_x;
    s32 tile_y;
    ObjectPosition *object_pos;
    ActorRecord *owner_state;
    ObjectPosition *owner_pos;
    s16 *direction_table;
    ActionOffsetObjectBody *object_state;
    ObjectNodeHeader *object;
    SpriteFrameState *render_flags;
    SpriteFrameState *sprite;

    owner_pos = beldo_script_node->position;
    owner_state = NODE_BODY(beldo_script_node);
    object = allocate_list_node(NODE_WITH_SPRITE, &beldo_script_node->next);
    if (object != NULL) {
        object->update_callback = &update_scripted_sword_and_equip_player;
        object_state = NODE_BODY(object);
        register_node(object, project_sprite_chain);
        render_flags = object->sprite;
        render_flags->flags = (render_flags->flags & (~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS))) | SPRITE_HIDDEN;
        object_state->owner = owner_state;
        object_pos = object->position;
        object_pos->x.w.i = owner_pos->x.w.i;
        object_pos->y.w.i = owner_pos->y.w.i;
        object_pos->z.w.i = owner_pos->z.w.i;
        direction_table = beldo_large_direction_offsets;
        object_pos->x.w.i += direction_table[FACING_DIRECTION(owner_state->creature.facing) * 2] * 6;
        object_pos->y.w.i += direction_table[FACING_DIRECTION(owner_state->creature.facing) * 2 + 1] * 6;
        sprite = object->sprite;
        sprite->scale_x = sprite->scale_y = ONE;
        owner_x = owner_pos->x.w.i;
        tile_x = owner_x - TILE_SIZE / 2;
        if (tile_x < 0) {
            tile_x = (owner_x + 0x1F) >> TILE_SHIFT;
        } else {
            tile_x >>= TILE_SHIFT;
        }
        object_state->tile_x = tile_x;
        owner_y = owner_pos->y.w.i;
        tile_y = owner_y - TILE_SIZE / 2;
        if (tile_y < 0) {
            tile_y = (owner_y + 0x1F) >> TILE_SHIFT;
            object_state->tile_y = tile_y;
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
            sprite->source = beldo_action_offset_sprite_source;
            encounter_offset_object = object;
        } else {
            tile_y >>= TILE_SHIFT;
            object_state->tile_y = tile_y;
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
            sprite->source = beldo_action_offset_sprite_source;
            encounter_offset_object = object;
        }
    }
}
