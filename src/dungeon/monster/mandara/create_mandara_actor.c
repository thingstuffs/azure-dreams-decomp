#include "dungeon/monster/dragon.h"
#include "shared/sprite_part_command.h"
#include "dungeon/actor.h"
#include "shared/actor_status_flags.h"
#include "shared/slus_callbacks.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
#include "shared/entity.h"
#include "common.h"
#include "dungeon/system/random.h"
#include "shared/monster_ids.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "dungeon/actor/animation.h"
#include "engine/node.h"
#include "engine/node/allocation.h"
#include "dungeon/monster/beldo.h"
#include "dungeon/monster/cyclone.h"
#include "dungeon/monster/mandara.h"
#include "sdk/libgpu.h"
#include "dungeon/monster/zu.h"

typedef void (*Callback)(void);


#include "sdk/libgpu_types.h"
#include "dungeon/actor/state_ids.h"

/* Creates Mandara with frames at func_80175258, copies its palette row and four strips, and attempts tile
 * placement. */
ActorRecord *spawn_mandara_slot_g(s16 mode, s16 tile_x, s16 tile_y, s16 spawn_height)
{
    ObjectNodeHeader *created;
    ActorRecord *work = 0;
    ObjectPosition *position;
    SpriteFrameState *monster;
    ActorRecord *actor;
    s32 kind;
    RECT rect;

    created = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (created != 0) {
        s32 flags0;
        s32 flags1;
        s32 value;
        SpritePartCommand *entry;
        s32 i;

        work = NODE_BODY(created);
        (created ->update_callback) = update_mandara_motion_and_facing;
        work->species = MONSTER_MANDARA;
        register_node(created, project_sprite_chain);

        position = created ->position;
        position->z.w.i = spawn_height;
        monster = created ->sprite;
        monster->tile_y = tile_y;
        actor = work;
        monster->frameTable = func_80175258;
        monster->tile_x = tile_x;

        kind = mode & 3;
        if (kind == 1) {
            flags0 = work->flags14 | (ACTOR_CLASS_ENABLED | ACTOR_PARTY_MEMBER);
            flags1 = work->flags1C | (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            work->flags14 = flags0;
            work->flags1C = flags1;
        } else if (kind >= 2) {
            work->flags14 |= ACTOR_CLASS_ENABLED;
            work->flags1C |= ACTOR_PLAYER_SIDE;
        } else {
            if ((mode & ~3) == 0 &&
                !(work->flags14 & ACTOR_RESIST_SLEEP)) {
                value = generate_random_value();
                if (value & 1) {
                    work->flags1C |= ACTOR_ASLEEP;
                    value = generate_random_value();
                    set_or_clear_actor_status_slot(work, STATUS_SLEEP, (value & 0x3F) | 0x20);
                    monster->frameTable = func_80175298;
                }
            }
        }

        initialize_actor_sprite_and_animation(created, position, monster, mode);
        i = 0;
        value = monster->clut;
        actor->action_id = ACTOR_STATE_NONE;
        actor->route_room = -1;
        actor->action_callback.handler = update_mandara_behavior;
        actor->tail.scratch.mandara.palette = value;

        entry = monster->source;
        while (1) {
            if (!(entry[i].flags & SPRITE_PART_CALLBACK)) {
                entry = monster->source;
                rect.y = entry[i].clut >> 6;
                break;
            }
            i++;
        }
        rect.x = 0;
        rect.w = 0x100;
        rect.h = 1;
        MoveImage(&rect, 0, rect.y - 1);

        rect.w = 0x10;
        rect.x = 0x30;
        rect.y--;
        do {
            MoveImage(&rect, rect.x - 0x30, rect.y);
            rect.x += 0x40;
        } while (rect.x < 0x100);

        try_move_actor_to_valid_position(actor, position, monster, work);
    }
    return work;
}
