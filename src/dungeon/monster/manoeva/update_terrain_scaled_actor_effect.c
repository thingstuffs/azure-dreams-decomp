#include "shared/actor_status_ids.h"
#include "dungeon/monster/manoeva.h"
#include "common.h"
#include "shared/object_flags.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/level.h"
#include "engine/entity.h"
#include "sdk/libgte.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"
#include "shared/direction.h"

/* Updates effect position and animated scales, flagging invalid or fully expanded effects. */
void update_terrain_scaled_actor_effect(ManoevaTerrainEffectBody *effect, ObjectPosition *position,
                                        SpriteFrameState *sprite) {
    ObjectNodeHeader *owner_base;
    ActorRecord *owner;
    ObjectPosition *source_position;
    s16 target_scale;
    s16 sampled_height;
    s32 scale_goal;
    s16 height_scale;
    s16 next_scale;
    u16 scale_value;
    u8 owner_action;

    height_scale = ONE;
    target_scale = height_scale;
    if (effect->expanding == 0) {
        if (*effect->owner_action_state_flags & 1) {
            target_scale = 0x1400;
        }

        owner_base = effect->owner_node;
        owner = NODE_BODY(owner_base);
        if ((owner->creature.state_flags & ACTOR_SHRINK_DONE) ||
            (owner_base->flags & NODE_REMOVE) ||
            (owner->action_callback.handler == update_manoeva_stand_in_and_restore) ||
            (get_entity_effect_value(&owner->creature, STATUS_FROG) != 0)) {
            NODE_MARK_REMOVE(effect);
            return;
        }

        if ((s8)owner->creature.speed_scale != ACTOR_SPEED_SCALE_PREVIEW) {
            ObjectPosition *sample_position = effect->owner_position;

            sampled_height = sample_terrain_surface_height(sample_position->x.w.i, sample_position->y.w.i,
                                                           sample_position->z.w.i - 4);
        } else {
            sampled_height = effect->owner_position->z.w.i;
        }

        source_position = effect->owner_position;
        height_scale -= (sampled_height - source_position->z.w.i) << 6;
        if (height_scale < 0) {
            height_scale = 0;
        }
        if (height_scale >= 0x1801) {
            height_scale = 0;
        }

        if (height_scale >= 0xF81) {
            position->x.w.i = source_position->x.w.i;
            position->y.w.i = effect->owner_position->y.w.i;
            position->z.w.i = sampled_height;

            scale_goal = target_scale;
            if (scale_goal == ONE) {
                scale_value = effect->base_scale;
                if (effect->base_scale >= 0x1001) {
                    next_scale = scale_value - 0x400;
                    effect->base_scale = next_scale;
                    if (next_scale < ONE) {
                        effect->base_scale = scale_goal;
                    }
                } else {
                    next_scale = scale_value + 0x400;
                    effect->base_scale = next_scale;
                    if (next_scale >= 0x1001) {
                        effect->base_scale = scale_goal;
                    }
                }
            } else {
                effect->base_scale += 0x800;
                if (scale_goal < effect->base_scale) {
                    effect->base_scale = target_scale;
                }
            }
        } else {
            effect->base_scale -= 0x400;
            if (effect->base_scale < 0) {
                effect->base_scale = 0;
            }
        }

        sprite->clut = effect->owner_sprite->clut;
        sprite->color.word = effect->owner_sprite->color.word;
        sprite->scale_x = effect->base_scale +
                          (rcos(effect->wobble_phase << 8) >> 4);
        sprite->scale_y = effect->base_scale +
                          (rsin(effect->wobble_phase << 8) >> 4);

        owner_action = *effect->owner_action;
        if (owner_action == ACTOR_STATE_WALK) {
            effect->corner[0].cosine_scale =
                (rcos(effect->wobble_phase << 8) >> 3) + ONE;
            effect->corner[0].sine_scale =
                (rsin(effect->wobble_phase << 8) >> 3) + ONE;
            effect->corner[1].cosine_scale =
                (rcos((effect->wobble_phase << 8) + ANGLE_STEP) >> 3) + ONE;
            effect->corner[1].sine_scale =
                (rsin((effect->wobble_phase << 8) + ANGLE_STEP) >> 3) + ONE;
            effect->corner[2].cosine_scale =
                (rcos((effect->wobble_phase << 8) + ANGLE_QUARTER_TURN) >> 3) + ONE;
            effect->corner[2].sine_scale =
                (rsin((effect->wobble_phase << 8) + ANGLE_QUARTER_TURN) >> 3) + ONE;
            effect->corner[3].cosine_scale =
                (rcos((effect->wobble_phase << 8) + 0x600) >> 3) + ONE;
            effect->corner[3].sine_scale =
                (rsin((effect->wobble_phase << 8) + 0x600) >> 3) + ONE;
        } else if (owner_action == ACTOR_STATE_ARRIVE) {
            effect->base_scale = 0;
        } else {
            effect->corner[0].cosine_scale = effect->corner[0].sine_scale = effect->corner[1].cosine_scale =
                effect->corner[1].sine_scale = effect->corner[2].cosine_scale = effect->corner[2].sine_scale =
                    effect->corner[3].cosine_scale = effect->corner[3].sine_scale = ONE;
        }
    } else {
        sprite->scale_x += 0x100;
        if (sprite->scale_x > ONE * 2) {
            NODE_MARK_REMOVE(effect);
            return;
        }
        sprite->scale_y += 0x100;
    }
    effect->wobble_phase++;
}
