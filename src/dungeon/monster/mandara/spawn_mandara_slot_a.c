#include "shared/sprite_part_command.h"
#include "dungeon/monster/spawn_slots.h"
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

typedef struct ActionState ActionState;
typedef struct ActorMotion ActorMotion;
typedef struct ActorSprite ActorSprite;
typedef struct CreatureState CreatureState;

typedef void (*Callback)(void);

#include "sdk/libgpu_types.h"
#include "dungeon/actor/state_ids.h"

/* Creates a monster actor and initializes its state, placement, and palette. */
/* Creates Mandara with frames at mandara_slot_a_direction_frames, copies its palette row and four strips, and attempts tile
 * placement. */
void *spawn_mandara_slot_a(s16 spawn_flags, s16 tile_x, s16 tile_y, s32 heading)
{
    s32 kind;
    ActorRecord *actor_state;
    ActorRecord *actor;
    ObjectNodeHeader *created;
    ObjectPosition *position;
    SpriteFrameState *monster;
    RECT palette_strip;
    s32 appearance_id;
    s32 palette_y;
    SpritePartCommand *entry;
    s32 entry_index;
    s32 twice_index;
    RECT *palette_rect;

    actor_state = 0;
    created = allocate_list_node(0x112, &scene_object_list_anchor.next);
    if (created != 0) {
        actor = NODE_BODY(created);
        actor_state = actor;
        created->update_callback = D_8014CB40;
        actor_state->species = MONSTER_MANDARA;
        register_node(created, project_sprite_chain);

        position = created->position;
        position->z.w.i = heading;
        monster = created->sprite;
        kind = spawn_flags & 3;
        monster->tile_y = tile_y;
        monster->frameTable = mandara_slot_a_direction_frames;
        monster->tile_x = tile_x;

        if (kind == 1) {
            actor_state->flags14 |= (ACTOR_CLASS_ENABLED | ACTOR_PARTY_MEMBER);
            actor_state->flags1C |= (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
        } else if (kind >= 2) {
            actor_state->flags14 |= ACTOR_CLASS_ENABLED;
            actor_state->flags1C |= ACTOR_PLAYER_SIDE;
        } else if ((s16)(spawn_flags & -4) == 0) {
            if ((actor_state->flags14 & ACTOR_RESIST_SLEEP) == 0) {
                if ((generate_random_value() & 1) != 0) {
                    actor_state->flags1C |= ACTOR_ASLEEP;
                    set_or_clear_actor_status_slot(actor_state, STATUS_SLEEP, (generate_random_value() & 0x3F) | 0x20);
                    monster->frameTable = mandara_slot_a_sleep_direction_frames;
                }
            }
        }

        initialize_actor_sprite_and_animation(created, position, monster, spawn_flags);

        entry_index = 0;
        appearance_id = monster->clut;
        actor->action_id = ACTOR_STATE_NONE;
        actor->route_room = -1;
        actor->action_callback.handler = &update_creature_action_and_animation;
        actor->tail.scratch.mandara.palette = appearance_id;

        entry = monster->source;
        while (1) {
            twice_index = entry_index << 1;
            if (!(entry->flags & 0x20)) {
                break;
            }
            entry++;
            entry_index++;
        }

        palette_rect = &palette_strip;
        palette_y = ((SpritePartCommand *)((u8 *)monster->source + ((twice_index + entry_index) * 4)))->clut >> 6;
        palette_strip.x = 0;
        palette_strip.y = palette_y;
        palette_strip.w = 0x100;
        palette_strip.h = 1;
        MoveImage(palette_rect, 0, palette_y - 1);

        palette_strip.w = 0x10;
        palette_strip.x = 0x30;
        palette_strip.y--;
        do {
            MoveImage(&palette_strip, palette_strip.x - 0x30, palette_strip.y);
            palette_strip.x += 0x40;
        } while (palette_strip.x < 0x100);

        try_move_actor_to_valid_position(actor, position, monster, actor_state);
    }

    return actor_state;
}
