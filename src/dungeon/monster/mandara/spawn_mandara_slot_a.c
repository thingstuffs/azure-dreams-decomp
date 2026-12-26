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
#include "dungeon/monster/dragon.h"

/* Creates a monster actor and initializes its state, placement, and palette. */
/* Creates Mandara with frames at mandara_slot_a_direction_frames, copies its palette row and four strips, and attempts tile
 * placement. */
ActorRecord *spawn_mandara_slot_a(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height)
{
    s32 kind;
    ActorRecord *actor_state;
    ActorRecord *actor;
    ObjectNodeHeader *created;
    ObjectPosition *position;
    SpriteFrameState *monster;
    RECT palette_strip;
    s32 appearance_id;
    SpritePartCommand *entry;
    s32 entry_index;

    actor_state = 0;
    created = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (created != 0) {
        actor = NODE_BODY(created);
        actor_state = actor;
        created->update_callback = update_monster_motion_and_facing;
        actor_state->species = MONSTER_MANDARA;
        register_node(created, project_sprite_chain);

        position = created->position;
        position->z.w.i = spawn_height;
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
        } else if ((spawn_flags & -4) == 0) {
            if ((actor_state->flags14 & ACTOR_RESIST_SLEEP) == 0) {
                if ((generate_random_value() & 1) != 0) {
                    actor_state->flags1C |= ACTOR_ASLEEP;
                    set_or_clear_actor_status_slot(actor_state, STATUS_SLEEP, NEW_MONSTER_SLEEP_TIME());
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
            if (!(entry[entry_index].flags & SPRITE_PART_CALLBACK)) {
                entry = monster->source;
                palette_strip.y = entry[entry_index].clut >> 6;
                break;
            }
            entry_index++;
        }
        palette_strip.x = 0;
        palette_strip.w = 0x100;
        palette_strip.h = 1;
        MoveImage(&palette_strip, 0, palette_strip.y - 1);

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
