#include "shared/entity.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
#include "shared/object_node.h"
#include "dungeon/monster/stealth/spawn_stealth_slot_d.h"
#include "shared/monster_ids.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/monster/stealth/spawn_stealth_slot_d.h"
#include "dungeon/effect/screen.h"

/* Creates a Stealth actor, initializes its status and tile, and optionally unlinks its translucent render
 * node. */
void *spawn_stealth(s16 mode, s16 value24, s16 value25, s16 value0A)
{
    s32 modeBits;
    s32 optionValue;
    ObjectNodeHeader *objectBaseForCallbacks;
    SpriteFrameState *data0C;
    ObjectPosition *data08;
    ActorRecord *objectState;
    ObjectNodeHeader *objectBase;
    ActorRecord *result;
    void *body;

    result = 0;
    optionValue = 1;
    objectBase = allocate_list_node(274, &scene_object_list_anchor.next);
    if (objectBase != 0) {
        body = objectBase + 1;
        result = body;
        objectBase->update_callback = func_8015EA8C;
        result->species = MONSTER_STEALTH;
        register_node(objectBase, project_sprite_chain);
        data08 = *(void ** *)&objectBase->position;
        data08->z.w.i = value0A;
        data0C = objectBase->sprite;
        data0C->tile_y = value25;
        objectState = (ActorRecord *)body;
        data0C->frameTable = stealth_slot_d_direction_frames;
        modeBits = mode & 3;
        data0C->tile_x = value24;
        if (modeBits == 1) {
            result->flags14 |= (ACTOR_CLASS_ENABLED | ACTOR_PARTY_MEMBER);
            result->flags1C |= (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
        } else if (modeBits >= 2) {
            result->flags14 |= ACTOR_CLASS_ENABLED;
            result->flags1C |= ACTOR_PLAYER_SIDE;
        } else if (((mode & ~3) << 16) == 0) {
            if (!(result->flags14 & ACTOR_RESIST_SLEEP)) {
                if (generate_random_value() & 1) {
                    result->flags1C |= ACTOR_ASLEEP;
                    set_or_clear_actor_status_slot(result, STATUS_SLEEP, (generate_random_value() & 0x3F) | 0x20);
                    data0C->frameTable = stealth_slot_d_sleep_direction_frames;
                }
            }
            optionValue = generate_random_value() & 3;
        }
        initialize_actor_sprite_and_animation(objectBase, data08, data0C, mode);
        objectState->action_id = 0xFF;
        objectState->route_room = -1;
        objectState->unk_8C.address = func_8015EF74;
        objectState->unk_A4.halves.low = -1;
        if (optionValue != 0) {
            objectState->unk_A4.halves.high = 0;
        } else {
            objectBaseForCallbacks = NODE_HEADER(objectState);
            objectState->unk_A4.halves.high = 1;
            data0C->tpage_abr = 0x60;
            data0C->flags |= 0xC;
            data0C->clut -= 0x80;
            unlink_node(objectBaseForCallbacks);
            retire_tracked_effect_by_id(objectBaseForCallbacks);
        }
        try_move_actor_to_valid_position(objectState, data08, data0C, result);
    }
    return result;
}
