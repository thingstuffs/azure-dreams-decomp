#include "shared/actor_status_flags.h"
#include "dungeon/monster/spawn_slots.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "dungeon/system/random.h"
#include "shared/monster_ids.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "dungeon/actor.h"
#include "dungeon/actor/animation.h"
#include "engine/node/allocation.h"
#include "dungeon/actor/status.h"
#include "engine/node.h"
#include "dungeon/monster/zu.h"
#include "dungeon/actor/state_ids.h"







/* Spawn this overlay's 0x112 object: put it at the given tile and height, apply the 0x6000 or 0x2000 flag pair the low two bits of flags select (or, with all flags clear, put it to sleep half of the time unless it resists sleep), and run the two setup calls. */
/* Creates Zu with default frames at zu_slot_e_direction_frames, applies spawn flags, and attempts valid tile placement. */
ActorRecord *create_configured_overlay_actor_third(s16 flags, s16 tile_x, s16 tile_y, s16 spawn_height)
{
    s32 kind;
    ActorRecord *work = 0;
    ObjectNodeHeader *obj;
    ObjectPosition *part_a;
    SpriteFrameState *part_b;
    ActorRecord *actor;
    s32 left;
    s32 right;
    s8 saved_tile_x;
    s8 saved_tile_y;

    saved_tile_x = tile_x;
    saved_tile_y = tile_y;
    obj = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (obj != 0) {
        work = NODE_BODY(obj);
        obj->update_callback = update_zu_movement;
        work->species = MONSTER_ZU;
        register_node(obj, project_sprite_chain);

        part_a = obj->position;
        part_a->z.w.i = spawn_height;
        part_b = obj->sprite;
        kind = flags & 3;
        part_b->tile_y = saved_tile_y;
        actor = work;
        part_b->frameTable = zu_slot_e_direction_frames;
        part_b->tile_x = saved_tile_x;

        if (kind == 1) {
            left = work->flags14 | (ACTOR_CLASS_ENABLED | ACTOR_PARTY_MEMBER);
            right = work->flags1C | (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            work->flags14 = left;
            work->flags1C = right;
        } else if (kind >= 2) {
            left = work->flags14 | ACTOR_CLASS_ENABLED;
            right = work->flags1C | ACTOR_PLAYER_SIDE;
            work->flags14 = left;
            work->flags1C = right;
        } else {
            if ((flags & ~3) == 0) {
                if (!(work->flags14 & ACTOR_RESIST_SLEEP)) {
                    left = generate_random_value();
                    if (left & 1) {
                        work->flags1C |= ACTOR_ASLEEP;
                        set_or_clear_actor_status_slot(work, STATUS_SLEEP,
                                      (generate_random_value() & 0x3F) | 0x20);
                        part_b->frameTable = zu_slot_e_sleep_direction_frames;
                    }
                }
            }
        }
        initialize_actor_sprite_and_animation(obj, part_a, part_b, flags);
        actor->action_id = ACTOR_STATE_NONE;
        actor->route_room = -1;
        actor->action_callback.handler = update_zu_behavior;
        work->flags1C |= ACTOR_HOVERING;
        actor->action_work.parts.ticks = 0;
        actor->height_offset.parts.high = -0x30;
        try_move_actor_to_valid_position(actor, part_a, part_b, work);
    }
    return work;
}
