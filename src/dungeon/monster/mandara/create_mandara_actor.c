#include "shared/sprite_part_command.h"
#include "shared/entity.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "dungeon/system/random.h"
#include "shared/monster_ids.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "dungeon/actor.h"
#include "dungeon/actor/animation.h"
#include "engine/node/allocation.h"
#include "engine/node.h"
#include "dungeon/actor/status.h"
#include "dungeon/monster/mandara.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_types.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/monster/dragon.h"
#include "dungeon/monster/mandara_frames.h"

/* Creates Mandara at a tile. The low two bits of spawn_flags choose the side: 1 a party member, 2 and 3 on the
 * player's side only. When no flag is set the monster sleeps in half of the cases, unless it resists sleep.
 * The palette row of its first part without SPRITE_PART_CALLBACK is copied one line up. In that copy the 16 colours at
 * x = 0x30, 0x70, 0xB0 and 0xF0 are copied to the place 0x30 to the left. */
ActorRecord *spawn_mandara(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height)
{
    s32 spawn_side;
    ActorRecord *actor;
    ActorRecord *body;
    ObjectNodeHeader *node;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    RECT palette_strip;
    s32 palette;
    SpritePartCommand *part;
    s32 part_index;

    actor = NULL;
    node = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (node != NULL) {
        body = NODE_BODY(node);
        actor = body;
        node->update_callback = update_monster_motion_and_facing;
        actor->creature.species = MONSTER_MANDARA;
        register_node(node, project_sprite_chain);

        position = node->position;
        position->z.w.i = spawn_height;
        sprite = node->sprite;
        spawn_side = spawn_flags & MONSTER_SPAWN_SIDE_MASK;
        sprite->tile_y = tile_y;
        sprite->frameTable = mandara_direction_frames;
        sprite->tile_x = tile_x;

        if (spawn_side == MONSTER_SPAWN_FAMILIAR) {
            actor->creature.property_flags |= (ACTOR_BASE_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            actor->creature.state_flags |= (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
        } else if (spawn_side >= MONSTER_SPAWN_HELPER) {
            actor->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE;
            actor->creature.state_flags |= ACTOR_PLAYER_SIDE;
        } else if ((spawn_flags & ~MONSTER_SPAWN_SIDE_MASK) == 0) {
            if ((actor->creature.property_flags & ACTOR_RESIST_SLEEP) == 0) {
                if ((generate_random_value() & 1) != 0) {
                    actor->creature.state_flags |= ACTOR_ASLEEP;
                    set_or_clear_actor_status_slot(actor, STATUS_SLEEP, NEW_MONSTER_SLEEP_TIME());
                    sprite->frameTable = mandara_sleep_direction_frames;
                }
            }
        }

        initialize_actor_sprite_and_animation(node, position, sprite, spawn_flags);

        part_index = 0;
        palette = sprite->clut;
        body->action_id = ACTOR_STATE_NONE;
        body->route_room = ROUTE_ROOM_NONE;
        body->action_callback.handler = update_mandara_behavior;
        body->tail.scratch.mandara.palette = palette;

        part = sprite->source;
        while (1) {
            if (!(part[part_index].flags & SPRITE_PART_CALLBACK)) {
                part = sprite->source;
                palette_strip.y = part[part_index].clut >> CLUT_Y_SHIFT;
                break;
            }
            part_index++;
        }
        palette_strip.x = 0;
        palette_strip.w = MANDARA_PALETTE_COLORS;
        palette_strip.h = 1;
        MoveImage(&palette_strip, 0, palette_strip.y - 1);

        palette_strip.w = PALETTE_COLORS;
        palette_strip.x = MANDARA_SLEEP_COLOR_OFFSET;
        palette_strip.y--;
        do {
            MoveImage(&palette_strip, palette_strip.x - MANDARA_SLEEP_COLOR_OFFSET, palette_strip.y);
            palette_strip.x += 0x40;
        } while (palette_strip.x < MANDARA_PALETTE_COLORS);

        try_move_actor_to_valid_position(body, position, sprite, actor);
    }

    return actor;
}
