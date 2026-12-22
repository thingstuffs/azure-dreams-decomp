#include "shared/actor_status_ids.h"
#include "dungeon/monster/manoeva.h"
#include "common.h"
#include "shared/object_flags.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/level.h"
#include "engine/entity.h"
#include "sdk/libgte.h"
#include "shared/actor_status_flags.h"








/* Updates effect position and animated scales, flagging invalid or fully expanded effects. */
void update_terrain_scaled_actor_effect(ManoevaTerrainEffectBody *effect, MovingPosition *out_position, SpriteFrameState *sprite)
{
    ObjectNodeHeader *owner_base;
    ActorRecord *owner;
    ObjectPosition *source_position;
    s16 target_scale;
    s16 sampled_height;
    s32 scale_cap;
    s16 height_scale;
    s16 next_scale;
    u16 scale_value;
    u8 effect_kind;

    height_scale = 0x1000;
    target_scale = height_scale;
    if (effect->expanding == 0) {
        if (*effect->owner_action_flags & 1) {
            target_scale = 0x1400;
        }

        owner_base = effect->owner_node;
        owner = NODE_BODY(owner_base);
        if ((owner->flags1C & ACTOR_SHRINK_DONE) ||
            (owner_base->flags & NODE_REMOVE) ||
            (owner->action_callback.handler == transfer_linked_object_state) ||
            ((s16)get_entity_effect_value(owner, STATUS_FROG) != 0)) {
            NODE_MARK_REMOVE(effect);
            return;
        }

        if (((s8)owner->unk_87) != -1) {
            ObjectPosition *sample_position = effect->owner_position;

            sampled_height = sample_terrain_surface_height(sample_position->x.w.i, sample_position->y.w.i,
                                sample_position->z.w.i - 4);
        } else {
            sampled_height = (u16)effect->owner_position->z.w.i;
        }

        source_position = effect->owner_position;
        height_scale = height_scale - ((sampled_height - source_position->z.w.i) << 6);
        if (height_scale < 0) {
            height_scale = 0;
        }
        if (height_scale >= 0x1801) {
            height_scale = 0;
        }

        if (height_scale >= 0xF81) {
            out_position->x = source_position->x.w.i;
            out_position->y = effect->owner_position->y.w.i;
            out_position->z = sampled_height;

            scale_cap = target_scale;
            if (scale_cap == 0x1000) {
                scale_value = effect->base_scale;
                if (effect->base_scale >= 0x1001) {
                    next_scale = scale_value - 0x400;
                    effect->base_scale = next_scale;
                    if (next_scale < 0x1000) {
                        effect->base_scale = scale_cap;
                    }
                } else {
                    next_scale = scale_value + 0x400;
                    effect->base_scale = next_scale;
                    if (next_scale >= 0x1001) {
                        effect->base_scale = scale_cap;
                    }
                }
            } else {
                effect->base_scale += 0x800;
                if (scale_cap < (s16)effect->base_scale) {
                    effect->base_scale = target_scale;
                }
            }
        } else {
            effect->base_scale -= 0x400;
            if ((s16)effect->base_scale < 0) {
                effect->base_scale = 0;
            }
        }

        sprite->clut = effect->owner_sprite->clut;
        sprite->color.word = effect->owner_sprite->color.word;
        sprite->scale_x = effect->base_scale +
            (rcos(effect->wobble_phase << 8) >> 4);
        sprite->scale_y = effect->base_scale +
            (rsin(effect->wobble_phase << 8) >> 4);

        effect_kind = *effect->owner_action;
        if (effect_kind == 0xF) {
            effect->corner0_scale_x =
                (rcos(effect->wobble_phase << 8) >> 3) + 0x1000;
            effect->corner0_scale_y =
                (rsin(effect->wobble_phase << 8) >> 3) + 0x1000;
            effect->corner1_scale_x =
                (rcos((effect->wobble_phase << 8) + 0x200) >> 3) + 0x1000;
            effect->corner1_scale_y =
                (rsin((effect->wobble_phase << 8) + 0x200) >> 3) + 0x1000;
            effect->corner2_scale_x =
                (rcos((effect->wobble_phase << 8) + 0x400) >> 3) + 0x1000;
            effect->corner2_scale_y =
                (rsin((effect->wobble_phase << 8) + 0x400) >> 3) + 0x1000;
            effect->corner3_scale_x =
                (rcos((effect->wobble_phase << 8) + 0x600) >> 3) + 0x1000;
            effect->corner3_scale_y =
                (rsin((effect->wobble_phase << 8) + 0x600) >> 3) + 0x1000;
        } else if (effect_kind == 0) {
            effect->base_scale = 0;
        } else {
            effect->corner0_scale_x = effect->corner0_scale_y = effect->corner1_scale_x =
                effect->corner1_scale_y = effect->corner2_scale_x = effect->corner2_scale_y =
                effect->corner3_scale_x = effect->corner3_scale_y = 0x1000;
        }
    } else {
        sprite->scale_x += 0x100;
        if ((s16)sprite->scale_x > 0x2000U) {
            NODE_MARK_REMOVE(effect);
            return;
        }
        sprite->scale_y += 0x100;
    }
    effect->wobble_phase++;
}
