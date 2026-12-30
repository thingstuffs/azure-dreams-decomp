#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/dungeon_sprite_data.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/dungeon_moving_views.h"
#include "engine/texture.h"
#include "slus.h"
#include "engine/node.h"
#include "dungeon/monster/u_boat.h"
#include "dungeon/effect/shade.h"
#include "engine/scene.h"
#include "dungeon/effect/shade_callbacks_api.h"

/* Update sprite facing and animation, then spawn an effect when the countdown expires. */
void update_facing_and_spawn_sprite_on_expiry(UBoatSpellEffectBody *body, ObjectPosition *position,
                                              SpriteFrameState *sprite) {
    SVECTOR delta;
    s16 facing;
    u8 *direction_frames;
    SpriteFrameState *effect_render;
    SpriteFrameState *source_sprite;
    ObjectPosition *effect_pos;
    ObjectNodeHeader *effect;

    facing = VIEW_DIRECTION(body->facing_angle);
    if (body->direction_index != facing) {
        direction_frames = sprite->frameTable;
        if (direction_frames != NULL) {
            set_sprite_group_frame(sprite, direction_frames[facing], sprite->frame_index);
        }
        body->direction_index = facing;
    }
    advance_sprite_animation_and_textures(sprite);
    body->ticks_remaining--;
    if (body->ticks_remaining <= 0) {
        effect = alloc_flagged_object_node(NODE_WITH_SPRITE);
        if (effect != NULL) {
            register_node(effect, project_sprite_chain);
            effect_render = effect->sprite;
            effect_render->tpage_abr = BLEND_ADD;
            effect_render->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            effect_pos = effect->position;
            effect_pos->x.w.i = position->x.w.i;
            effect_pos->y.w.i = position->y.w.i;
            effect_pos->z.w.i = position->z.w.i;
            effect_render = effect->sprite;
            effect_render->scale_x = effect_render->scale_y = ONE * 3 / 2;
            effect_render->color.c.r = effect_render->color.c.g = effect_render->color.c.b = COLOR_NEUTRAL_LEVEL;
            effect_render->depth_bias = sprite->depth_bias;
            effect->update_callback = update_effect_until_animation_ends;
            source_sprite = NODE_HEADER(body)->sprite;
            if (get_sprite_attachment_offset(source_sprite->source, source_sprite, &delta, 0) != NULL) {
                effect_pos->x.w.i += delta.vx;
                effect_pos->y.w.i += delta.vy;
                effect_pos->z.w.i += delta.vz;
            }
            select_record_entry_and_value(effect->sprite, effect_sprite_sources, EFFECT_SPRITE_DEFAULT);
        }
        NODE_MARK_REMOVE(body);
    }
}
