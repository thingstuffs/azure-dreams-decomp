#include "dungeon/player/held_item_kind_data.h"
#include "engine/scene.h"
#include "dungeon/actor/effect.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/object_flags.h"
#include "shared/entity.h"
#include "sdk/libgte.h"
#include "dungeon/player/item.h"
#include "shared/actor_status_flags.h"

/* Move the effect toward its target, pulse its brightness, and handle expiration. */
void update_held_item_attachment(HeldItemAttachment *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    SVECTOR offsets;
    s16 phase;
    s16 attachment_mode;
    s32 expiry_mode;
    s16 brightness;
    s16 update_result;
    DroppedItemNode *spawn_handle;
    s32 position_updated;
    s16 steps_left;
    u8 intensity;
    PlayerRecord *target;
    SpriteFrameState *source_sprite;
    DroppedObjectMotionBody *entity;

    phase = effect->phase;
    position_updated = 0;
    switch (phase) {
    case HELD_BEGIN_APPROACH:
        effect->approach_ticks = 6;
        effect->phase++;
    /* fallthrough */
    case HELD_TRACK_ATTACHMENT:
        /* The orientation helper reads the resident tile sprite's display prefix. */
        source_sprite = effect->source_sprite;
        if (get_sprite_attachment_offset(source_sprite->source, source_sprite, &offsets, 0) != NULL &&
            dungeon_player_actor->carried_or_pushed_object != NULL) {
            sprite->scale_x = ONE;
            steps_left = --effect->approach_ticks;
            if (steps_left > 0) {
                position->x.v += (effect->target_position->x.v + (offsets.vx << 16) - position->x.v) / steps_left;

                position->y.v +=
                    (effect->target_position->y.v + (offsets.vy << 16) - position->y.v) / effect->approach_ticks;

                position->z.v +=
                    (effect->target_position->z.v +
                     (offsets.vz << 16) - (effect->approach_ticks << 21) - position->z.v) /
                    effect->approach_ticks;
            } else {
                effect->approach_ticks = 0;
                position->x.w.i = effect->target_position->x.w.i +
                                  offsets.vx;
                position->y.w.i = effect->target_position->y.w.i +
                                  offsets.vy;
                position->z.w.i = effect->target_position->z.w.i +
                                  offsets.vz;
            }
            if (effect->attachment_mode == HELD_HIDE_UNTIL_ATTACHED) {
                effect->attachment_mode = HELD_REMOVE_IF_MISSING_UNLESS_PULSING;
            }
            position_updated = 1;
        } else {
            attachment_mode = effect->attachment_mode;
            if (attachment_mode == HELD_HIDE_UNTIL_ATTACHED) {
                sprite->scale_x = 0;
            } else if (attachment_mode == HELD_REMOVE_IF_MISSING_UNLESS_PULSING) {
                if (effect->pulse == 0) {
                    NODE_MARK_REMOVE(effect);
                }
            }
        }
    }

    if (effect->pulse != 0) {
        brightness = (rsin(effect->pulse_phase << 8) >> 6) + COLOR_NEUTRAL_LEVEL;
        intensity = sprite->color.c.r;
        intensity += (brightness - intensity) >> 2;
        sprite->color.c.r = intensity;
        sprite->color.c.g = intensity;
        sprite->color.c.b = intensity;
    }

    effect->pulse_phase++;
    effect->lifetime--;
    if (effect->lifetime <= 0) {
        expiry_mode = effect->expiry_mode;
        effect->lifetime = 0;
        if (expiry_mode == HELD_EXPIRE_CARRY) {
            spawn_handle = create_carryable_item_object(effect, position, sprite, primary_actor_record, effect->item,
                                                        -1);
            if (spawn_handle != NULL) {
                entity = &spawn_handle->body;
                target = dungeon_player_actor;
                target->carried_or_pushed_object = (ActorRecord *)entity; /* a dropped-item body: the carry code tells the two by the species, -1 for an item */
                entity->item = &held_item_record;
                entity->state_flags |= ACTOR_LIFTED;
                target->carried_or_pushed_object->creature.target = &target->actor; /* the carrier backlink of a lifted record */
                target->actor.creature.state_flags |= ACTOR_CARRYING;
                NODE_MARK_REMOVE(effect);
            }
        } else if (expiry_mode == HELD_EXPIRE_REMOVE) {
            NODE_MARK_REMOVE(effect);
        } else if (expiry_mode == HELD_EXPIRE_WHEN_DETACHED) {
            update_result = position_updated;
            if (update_result == 0) {
                NODE_MARK_REMOVE(effect);
            }
        }
    }
}
