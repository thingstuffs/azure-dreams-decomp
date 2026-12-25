#include "shared/actor_status_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "dungeon/monster/volcano/spawn_volcano_slot_d.h"
#include "shared/monster_ids.h"
#include "dungeon/actor/state_ids.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/monster/volcano/spawn_volcano_slot_f.h"
#include "dungeon/monster/volcano/spawn_variant_slot_c.h"

/* Spawn this overlay's 0x112 object: put it at the given tile and height, apply the 0x6000 or 0x2000 flag pair the low two bits of flags select (or, with all flags clear, put it to sleep half of the time unless it resists sleep), and run the two setup calls. */
/* Creates Volcano with default frames at volcano_frame_set_4, applies spawn flags, and attempts valid tile
 * placement. */
ActorRecord *spawn_volcano(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height)
{
    SpriteFrameState *arg3_part;
    ActorRecord *arg2_work;
    ActorRecord *result = NULL;
    ObjectNodeHeader *root;
    ObjectPosition *position;
    s16 held_flags;
    s32 kind;
    s8 saved_tile_x;
    s8 saved_tile_y;

    saved_tile_x = tile_x;
    saved_tile_y = tile_y;
    root = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    held_flags = spawn_flags;
    if (root != NULL) {
        result = NODE_BODY(root);
        result->species = MONSTER_VOLCANO;
        register_node(root, project_sprite_chain);

        position = root->position;
        kind = spawn_flags & 3;
        position->z.w.i = spawn_height;
        arg3_part = root->sprite;
        arg3_part->tile_x = saved_tile_x;
        arg3_part->tile_y = saved_tile_y;
        arg2_work = result;

        if (kind == 1) {
            result->action_callback.address = func_80158E5C;
            result->flags14 |= (ACTOR_CLASS_ENABLED | ACTOR_PARTY_MEMBER);
            result->flags1C |= (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            arg3_part->frameTable = volcano_slot_c_frame_set;
        } else {
            if (kind >= 2) {
                result->action_callback.address = func_80158E5C;
                result->flags14 |= ACTOR_CLASS_ENABLED;
                result->flags1C |= ACTOR_PLAYER_SIDE;
                arg3_part->frameTable = volcano_slot_c_frame_set;
            } else {
                if ((spawn_flags & ~3) == 0) {
                    if (!(result->flags14 & ACTOR_RESIST_SLEEP)) {
                        spawn_flags = generate_random_value();
                        if (spawn_flags & 1) {
                            set_or_clear_actor_status_slot(result, STATUS_SLEEP, (generate_random_value() & 0x3F) | 0x20);
                            arg3_part->frameTable = volcano_slot_c_sleep_direction_frames;
                        }
                    }
                    arg2_work->action_callback.address = func_80158E5C;
                    arg3_part->frameTable = volcano_slot_c_frame_set;
                } else {
                    result->action_callback.address = func_80158E5C;
                    arg3_part->frameTable = volcano_slot_c_frame_set;
                }

            }
        }
        root->update_callback = func_80158A58;
        initialize_actor_sprite_and_animation(root, position, arg3_part, held_flags);
        arg2_work->action_id = ACTOR_STATE_NONE;
        arg2_work->route_room = -1;
        try_move_actor_to_valid_position(arg2_work, position, arg3_part, result);
    }
    return result;
}
