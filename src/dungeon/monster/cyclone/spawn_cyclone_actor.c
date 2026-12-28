#include "shared/sprite_part_command.h"
#include "shared/actor_status_flags.h"
#include "engine/graphics.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "dungeon/system/random.h"
#include "shared/monster_ids.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor/animation.h"
#include "engine/node.h"
#include "engine/node/allocation.h"
#include "dungeon/actor.h"
#include "sdk/libgpu.h"

#include "dungeon/monster/cyclone.h"
#include "dungeon/monster/cyclone_frames.h"
#include "shared/slus_callbacks.h"
#include "dungeon/actor/state_ids.h"


/* Spawn this overlay's 0x112 object: put it at the given tile and height, apply the 0x6000 or 0x2000 flag pair the low two bits of flags select (or, with all flags clear, put it to sleep half of the time unless it resists sleep), and run the two setup calls. */
/* Creates Cyclone with frames at cyclone_move_direction_frames, loads a palette row from cyclone_palette_row, and attempts tile
 * placement. */
ActorRecord *spawn_cyclone(s16 flags, s16 tile_x, s16 tile_y, s16 spawn_height)
{
    ObjectNodeHeader *obj;
    ActorRecord *work = 0;
    ObjectPosition *part_a;
    SpriteFrameState *part_b;
    ActorRecord *actor;
    s32 kind;
    s32 left;
    s32 right;
    s8 saved_tile_x = tile_x;
    s8 saved_tile_y = tile_y;

    obj = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (obj != 0) {
        SpritePartCommand *cursor;
        s32 count;
        RECT palette_row;
        s16 value;

        work = NODE_BODY(obj);
        obj->update_callback = update_cyclone_actor;
        work->creature.species = MONSTER_CYCLONE;
        register_node(obj, project_sprite_chain);

        part_a = obj->position;
        part_a->z.w.i = spawn_height;
        part_b = obj->sprite;
        kind = flags & MONSTER_SPAWN_SIDE_MASK;
        part_b->tile_y = saved_tile_y;
        part_b->tile_x = saved_tile_x;
        actor = work;
        part_b->frameTable = cyclone_move_direction_frames;

        if (kind == MONSTER_SPAWN_FAMILIAR) {
            left = work->creature.property_flags | (ACTOR_BASE_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            right = work->creature.state_flags | (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            work->creature.property_flags = left;
            work->creature.state_flags = right;
        } else if (kind >= MONSTER_SPAWN_HELPER) {
            work->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE;
            work->creature.state_flags |= ACTOR_PLAYER_SIDE;
        } else {
            if ((flags & ~MONSTER_SPAWN_SIDE_MASK) == 0) {
                if (!(work->creature.property_flags & ACTOR_RESIST_SLEEP)) {
                    if (generate_random_value() & 1) {
                        set_or_clear_actor_status_slot(work, STATUS_SLEEP,
                                      NEW_MONSTER_SLEEP_TIME());
                        part_b->frameTable = cyclone_sleep_direction_frames;
                    }
                }
            }
        }

        initialize_actor_sprite_and_animation(obj, part_a, part_b, flags);
        actor->action_id = ACTOR_STATE_NONE;
        actor->route_room = -1;
        actor->action_callback.handler = dispatch_cyclone_actions;
        work->creature.state_flags |= ACTOR_HOVERING;
        actor->height_offset.parts.high = HOVER_HEIGHT;

        count = 0;

        cursor = part_b->source;
        while (1) {
            if (!(cursor[count].flags & SPRITE_PART_CALLBACK)) {
                cursor = part_b->source;
                value = (cursor[count].clut >> 6) - 1;
                break;
            }
            count++;
        }
        palette_row.y = value;
        actor->tail.scratch.cyclone.base_clut = value << 6;
        palette_row.w = 256;
        palette_row.x = 0;
        palette_row.h = 1;
        LoadImage(&palette_row, cyclone_palette_row);
        try_move_actor_to_valid_position(actor, part_a, part_b, work);
    }
    return work;
}
