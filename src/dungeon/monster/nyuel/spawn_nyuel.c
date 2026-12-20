#include "shared/actor_property_flags.h"
#include "engine/node/registration.h"
#include "dungeon/system/random.h"
#include "shared/actor_status_ids.h"
#include "shared/entity.h"
#include "dungeon/monster/nyuel.h"
#include "dungeon/monster/nyuel/spawn_factory_default.h"
#include "shared/monster_ids.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor/animation.h"
#include "engine/node/allocation.h"
#include "dungeon/actor.h"





/* Spawn this overlay's effect object: allocate it, fill its two parts from the attributes and arm its handlers. */
/* Creates Nyuel with spawn-mode flags and frames at func_80174ED8, then initializes its callbacks and tile
 * placement. */
void *spawn_nyuel(s16 spawn_flags, s16 tile_x, s32 tile_y, s32 spawn_height)
{
    s32 kind;
    void *work;
    s16 saved_height;
    s16 held_flags;
    ObjectNodeHeader *obj;
    s8 saved_tile_y;
    s8 saved_tile_x;
    ObjectPosition *part_a;
    s32 call_id;
    ObjectNodeHeader **list_head;

    held_flags = spawn_flags;
    work = 0;
    call_id = 0x112;
    saved_tile_x = tile_x;
    list_head = &scene_object_list_anchor.next;
    saved_height = spawn_height;
    saved_tile_y = tile_y;
    obj = allocate_list_node(call_id, list_head);
    if (obj != 0) {
        register SpriteFrameState *part_b;
        ActorRecord *actor;

        work = obj;
        work += 0x20;
        ((ActorRecord *)work)->species = MONSTER_NYUEL;
        register_node(obj, project_sprite_chain);

        part_a = obj->position;
        part_a->z.w.i = saved_height;
        part_b = obj->sprite;
        kind = held_flags & 3;
        part_b->tile_y = saved_tile_y;
        actor = work;
        part_b->tile_x = saved_tile_x;

        if (kind == 1) {
            s32 left_one;
            s32 right_one;

            actor->unk_8C.address = update_nyuel_behavior;
            left_one = actor->flags14 | (ACTOR_CLASS_ENABLED | ACTOR_PARTY_MEMBER);
            right_one = actor->flags1C | 0x6000;
            actor->flags14 = left_one;
            actor->flags1C = right_one;
            part_b->frameTable = func_80174ED8;
        } else if (kind >= 2) {
            s32 left_many;
            s32 right_many;

            actor->unk_8C.address = update_nyuel_behavior;
            left_many = actor->flags14 | ACTOR_CLASS_ENABLED;
            right_many = actor->flags1C | 0x2000;
            actor->flags14 = left_many;
            actor->flags1C = right_many;
            part_b->frameTable = func_80174ED8;
        } else {
            s32 test;
            u8 *callback_page;

            test = held_flags & ~3;
            test <<= 16;
            if (test != 0) {
                /* BYTES: Naming the callback changes the code for the shared stores (bytes-20261220-623-89, bytes-20261220-638). */
                callback_page = (u8 *)0x80170000;
            } else {
                if (actor->flags14 & ACTOR_RESIST_SLEEP) {
                    /* BYTES: Naming the callback changes the code for the shared stores (bytes-20261220-623-92, bytes-20261220-637-92). */
                    callback_page = (u8 *)0x80170000;
                } else if (!(generate_random_value() & 1)) {
                    /* BYTES: Naming the callback changes the code for the shared stores (bytes-20261220-623-94, bytes-20261220-637-94). */
                    callback_page = (u8 *)0x80170000;
                } else {
                    set_or_clear_actor_status_slot(work, STATUS_SLEEP,
                                  (generate_random_value() & 0x3F) | 0x20);
                    part_b->frameTable = func_80174F00;
                    /* BYTES: Naming the callback changes the code for the shared stores (bytes-20261220-623-99, bytes-20261220-637-99). */
                    callback_page = (u8 *)0x80170000;
                }
                actor->unk_8C.address = callback_page + 0xE9C;
                part_b->frameTable = func_80174ED8;
                goto callback_done;
            }
            ((ActorRecord *)work)->unk_8C.address = callback_page + 0xE9C;
            part_b->frameTable = func_80174ED8;
        }
callback_done:
        obj->update_callback = update_monster_facing_and_contact;
        initialize_actor_sprite_and_animation(obj, part_a, part_b, held_flags);
        actor->action_id = 0xFF;
        actor->route_room = -1;
        try_move_actor_to_valid_position(actor, part_a, part_b, work);
    }
    return work;
}
