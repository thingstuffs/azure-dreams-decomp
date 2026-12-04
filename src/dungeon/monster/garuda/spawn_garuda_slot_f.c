#include "shared/entity.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
/* cfail-repair: tf7-phase1-cache-v3 */
#include "common.h"
#include "dungeon/system/random.h"
#include "shared/monster_ids.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "m2c_compat.h"
#include "dungeon/actor.h"
#include "dungeon/actor/animation.h"
#include "engine/node/allocation.h"
#include "engine/node.h"
#include "dungeon/actor/status.h"
#include "dungeon/monster/garuda.h"



extern M2C_UNK D_8016AA78;
extern M2C_UNK garuda_slot_f_action_callback;
extern M2C_UNK garuda_slot_f_direction_frames;
extern M2C_UNK garuda_slot_f_sleep_direction_frames;

/* Spawn this overlay's 0x112 object: fill its two sub-parts from kind_id/variant/spawn_value, apply the 0x6000 or 0x2000 flag pair the low two bits of flags select (or the random 0x20-mask variant), and run the two setup calls. */
/* Creates Garuda with default frames at garuda_slot_f_direction_frames, applies spawn flags, and attempts valid tile
 * placement. */
void *spawn_garuda_slot_f(s16 flags, s16 kind_id, s16 variant, s16 spawn_value) {
    s32 kind;
    s16 final_arg0;
    s32 left;
    ActorRecord *work = NULL;
    void *body;
    ObjectNodeHeader *obj;
    ObjectPosition *part_a;
    SpriteFrameState *part_b;
    ActorRecord *actor;
    s8 saved_kind_id;
    s16 saved_spawn;
    s8 saved_variant;

    saved_kind_id = kind_id;
    saved_spawn = spawn_value;
    saved_variant = variant;
    obj = allocate_list_node(0x112, &scene_object_list_anchor.next);
    final_arg0 = flags;
    if (obj != NULL) {
        body = obj + 1;
        work = body;
        obj->update_callback = &D_8016AA78;
        work->species = MONSTER_GARUDA;
        register_node(obj, project_sprite_chain);
        part_a = obj->position;
        part_a->z.w.i = saved_spawn;
        part_b = obj->sprite;
        kind = flags & 3;
        part_b->tile_y = saved_variant;
        actor = body;
        part_b->frameTable = &garuda_slot_f_direction_frames;
        part_b->tile_x = saved_kind_id;
        if (kind == 1) {
            work->flags14 |= (ACTOR_CLASS_ENABLED | ACTOR_PARTY_MEMBER);
            work->flags1C |= (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
        } else if (kind >= 2) {
            work->flags14 |= ACTOR_CLASS_ENABLED;
            work->flags1C |= ACTOR_PLAYER_SIDE;
        } else {
            if (((flags & ~3) << 16) == 0) {
                if (!(work->flags14 & ACTOR_RESIST_SLEEP)) {
                    left = generate_random_value();
                    if (left & 1) {
                        work->flags1C |= ACTOR_ASLEEP;
                        set_or_clear_actor_status_slot(work, STATUS_SLEEP,
                                      (generate_random_value() & 0x3F) | 0x20);
                        part_b->frameTable = &garuda_slot_f_sleep_direction_frames;
                    }
                }
            }
        }
        initialize_actor_sprite_and_animation(obj, part_a, part_b, final_arg0);
        actor->action_id = 0xFF;
        actor->route_room = -1;
        actor->unk_8C.address = &garuda_slot_f_action_callback;
        work->flags1C |= 0x40000;
        actor->height_offset.parts.high = -0x18;
        try_move_actor_to_valid_position(actor, part_a, part_b, work);
    }
    return work;
}
