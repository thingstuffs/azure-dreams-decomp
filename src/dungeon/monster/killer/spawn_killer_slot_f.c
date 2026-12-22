#include "shared/actor_status_flags.h"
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
#include "dungeon/monster/killer.h"
#include "dungeon/monster/killer_frames.h"
#include "dungeon/actor/state_ids.h"







/* Creates a dungeon object and initializes its kind flags and part parameters. */
/* Creates Killer with default frames at killer_slot_f_default_frames, applies spawn flags, and attempts valid tile
 * placement. */
void *spawn_killer_slot_f(s16 kind_flags, s32 part_value_24, s32 part_value_25, s16 part_value_0a)
{
    s32 kind;
    ObjectNodeHeader *obj;
    ObjectPosition *part_a;
    SpriteFrameState *part_b;
    ActorRecord *work;
    ActorRecord *actor;
    s32 flags;
    s32 paired_flags;
    s16 tile_x;
    s16 tile_y;

    work = 0;
    tile_x = part_value_24;
    tile_y = part_value_25;
    obj = allocate_list_node(0x112, &scene_object_list_anchor.next);
    if (obj != 0) {
        work = NODE_BODY(obj);
        obj->update_callback = D_8016AA7C;
        work->species = MONSTER_KILLER;
        register_node(obj, project_sprite_chain);

        part_a = obj->position;
        part_a->z.w.i = part_value_0a;
        part_b = obj->sprite;
        kind = kind_flags & 3;
        part_b->tile_y = tile_y;
        actor = work;
        part_b->frameTable = killer_slot_f_default_frames;
        part_b->tile_x = tile_x;

        if (kind == 1) {
            flags = work->flags14 | (ACTOR_CLASS_ENABLED | ACTOR_PARTY_MEMBER);
            paired_flags = work->flags1C | (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            work->flags14 = flags;
            work->flags1C = paired_flags;
        } else if (kind >= 2) {
            flags = work->flags14 | ACTOR_CLASS_ENABLED;
            paired_flags = work->flags1C | ACTOR_PLAYER_SIDE;
            work->flags14 = flags;
            work->flags1C = paired_flags;
        } else {
            if (((s16)(kind_flags & ~3) == 0) &&
                !(work->flags14 & ACTOR_RESIST_SLEEP)) {
                flags = generate_random_value();
                if (flags & 1) {
                    work->flags1C |= ACTOR_ASLEEP;
                    set_or_clear_actor_status_slot(work, STATUS_SLEEP,
                                  (generate_random_value() & 0x3F) | 0x20);
                    part_b->frameTable = killer_frame_set_1;
                }
            }
        }

        initialize_actor_sprite_and_animation(obj, part_a, part_b, kind_flags);
        actor->action_id = ACTOR_STATE_NONE;
        actor->route_room = -1;
        actor->action_callback.handler = update_dungeon_entity_action_and_facing;
        try_move_actor_to_valid_position(actor, part_a, part_b, work);
    }
    return work;
}
