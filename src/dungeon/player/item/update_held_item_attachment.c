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

/* Move the effect toward its target, pulse its brightness, and handle expiration. */
void update_held_item_attachment(HeldItemAttachment *effect, ObjectPosition *position, SpriteFrameState *visual) {
    SVECTOR offsets;
    s16 state;
    s32 expiry_mode;
    s16 brightness;
    s32 current_x;
    s32 current_y;
    s32 current_z;
    register s16 update_result;
    DroppedItemNode *spawn_handle;
    register s32 position_updated;
    s16 steps_left;
    u8 intensity;
    PlayerRecord *target;
    SpriteFrameState *source_sprite;
    DroppedObjectMotionBody *entity;

    state = effect->phase;
    position_updated = 0;
    switch (state) {
    case 0:
        effect->approach_ticks = 6;
        effect->phase = effect->phase + 1;
    case 1:
        /* The orientation helper reads the resident tile sprite's display prefix. */
        source_sprite = (SpriteFrameState *)effect->source_sprite;
        if (resolve_record_orientation_or_fallback(source_sprite->source, source_sprite, &offsets, 0) != 0 &&((PlayerRecord *)dungeon_actor_ring_anchor)->unk_124 != 0) {
            visual->scale_x = 0x1000;
            steps_left = effect->approach_ticks - 1;
            effect->approach_ticks = steps_left;
            if (steps_left > 0) {
                current_x = position->x.v;
                position->x.v = current_x +
                    (effect->target_position->x.v +
                     (offsets.vx << 16) - current_x) / steps_left;

                current_y = position->y.v;
                position->y.v = current_y +
                    (effect->target_position->y.v +
                     (offsets.vy << 16) - current_y) / effect->approach_ticks;

                current_z = position->z.v;
                position->z.v = current_z +
                    (effect->target_position->z.v +
                     (offsets.vz << 16) - (effect->approach_ticks << 21) - current_z) /
                    effect->approach_ticks;
            } else {
                effect->approach_ticks = 0;
                position->x.unsigned_parts.integer = effect->target_position->x.unsigned_parts.integer
                    + (u16)offsets.vx;
                position->y.unsigned_parts.integer = effect->target_position->y.unsigned_parts.integer
                    + (u16)offsets.vy;
                position->z.unsigned_parts.integer = effect->target_position->z.unsigned_parts.integer
                    + (u16)offsets.vz;
            }
            if (effect->visibility == 0) {
                effect->visibility = 1;
            }
            position_updated = 1;
        } else {
            state = effect->visibility;
            if (state == 0) {
                visual->scale_x = 0;
            } else if (state == 1) {
                if (effect->pulse == 0) {
                    NODE_HEADER(effect)->flags |= NODE_REMOVE;
                    object_flag_block.flags |= OBJECT_REMOVE_PENDING;
                }
            }
        }
    }

    if (effect->pulse != 0) {
        brightness = (rsin(effect->pulse_phase << 8) >> 6) + 0x80;
        intensity = visual->color.c.r;
        intensity += (brightness - intensity) >> 2;
        visual->color.c.r = intensity;
        visual->color.c.g = intensity;
        visual->color.c.b = intensity;
    }

    effect->pulse_phase++;
    effect->lifetime--;
    if (effect->lifetime <= 0) {
        expiry_mode = effect->expiry_mode;
        effect->lifetime = 0;
        if (expiry_mode == 1) {
            spawn_handle = create_dropped_item_object(effect, position, visual, primary_actor_record, effect->item,
                -1);
            if (spawn_handle != 0) {
                entity = &spawn_handle->body;
                target = (PlayerRecord *)dungeon_actor_ring_anchor;
                target->unk_124 = entity;
                entity->item = (s32 *)&held_item_record;
                entity->state_flags |= 0x80000;
                /* BYTES: Read the newly stored player link before setting the item's owner. */
                ((DroppedObjectMotionBody *)target->unk_124)->source_actor = &target->actor;
                target->actor.flags1C |= 0x100000;
                NODE_HEADER(effect)->flags |= NODE_REMOVE;
                object_flag_block.flags |= OBJECT_REMOVE_PENDING;
            }
        } else if (expiry_mode == 2) {
            NODE_HEADER(effect)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        } else if (expiry_mode == 0) {
            update_result = position_updated;
            if (update_result == 0) {
                NODE_HEADER(effect)->flags |= NODE_REMOVE;
                object_flag_block.flags |= OBJECT_REMOVE_PENDING;
            }
        }
    }
}
