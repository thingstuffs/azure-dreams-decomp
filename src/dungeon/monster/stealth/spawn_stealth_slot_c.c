#include "shared/entity.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
#include "dungeon/monster/stealth/spawn_variant_slot_c.h"
#include "dungeon/monster/turn_dispatch.h"
#include "modules/dungeon_ovl_7f217800.h"
#include "shared/monster_ids.h"
#include "dungeon/actor/state_ids.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/effect/screen.h"

/* Spawn this overlay's 0x112 object: put it at the given tile and height, apply the 0x6000 or 0x2000 flag pair the low two bits of flags select, then finish through the mode branch that either zeroes or arms the actor's 0xA6 state. */
/* Creates Stealth with frames at stealth_slot_c_direction_frames; a random display variant changes sprite flags and unlinks the
 * node. */
ActorRecord *spawn_stealth(s16 flags, s16 tile_x, s16 tile_y, s16 spawn_height)
{
    s32 kind;
    s32 mode;
    ObjectNodeHeader *object_base;
    SpriteFrameState *part1;
    ObjectPosition *part0;
    ActorRecord *actor;
    ObjectNodeHeader *object;
    ActorRecord *result;

    result = 0;
    mode = 1;
    object = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (object != 0) {
        result = NODE_BODY(object);
        object->update_callback = func_80158A8C;
        result->species = MONSTER_STEALTH;
        register_node(object, project_sprite_chain);
        part0 = object->position;
        part0->z.w.i = spawn_height;
        part1 = object->sprite;
        part1->tile_y = tile_y;
        actor = result;
        part1->frameTable = stealth_slot_c_direction_frames;
        kind = flags & 3;
        part1->tile_x = tile_x;
        if (kind == 1) {
            result->flags14 |= (ACTOR_CLASS_ENABLED | ACTOR_PARTY_MEMBER);
            result->flags1C |= (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
        } else if (kind >= 2) {
            result->flags14 |= ACTOR_CLASS_ENABLED;
            result->flags1C |= ACTOR_PLAYER_SIDE;
        } else if ((flags & ~3) == 0) {
            if (!(result->flags14 & ACTOR_RESIST_SLEEP)) {
                if (generate_random_value() & 1) {
                    result->flags1C |= ACTOR_ASLEEP;
                    set_or_clear_actor_status_slot(result, STATUS_SLEEP, (generate_random_value() & 0x3F) | 0x20);
                    part1->frameTable = stealth_slot_c_sleep_direction_frames;
                }
            }
            mode = generate_random_value() & 3;
        }
        initialize_actor_sprite_and_animation(object, part0, part1, flags);
        actor->action_id = ACTOR_STATE_NONE;
        actor->route_room = -1;
        actor->action_callback.handler = dispatch_monster_actions_with_special;
        actor->action_data.halves.low = -1;
        if (mode != 0) {
            actor->action_data.halves.high = 0;
        } else {
            object_base = NODE_HEADER(actor);
            actor->action_data.halves.high = 1;
            part1->tpage_abr = BLEND_ADD_QUARTER;
            part1->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            part1->clut -= CLUT_ROWS(2);
            unlink_node(object_base);
            retire_tracked_effect_by_id(object_base);
        }
        try_move_actor_to_valid_position(actor, part0, part1, result);
    }

    return result;
}
