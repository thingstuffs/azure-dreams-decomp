#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/dungeon_sprite_data.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "records/Rec_D_80082E80.h"
#include "shared/dungeon_moving_views.h"
#include "engine/texture.h"
#include "slus.h"
#include "engine/node.h"
#include "dungeon/monster/u_boat.h"
#include "dungeon/effect/shade.h"
#include "engine/scene.h"
#include "dungeon/effect/shade_callbacks_api.h"



/* Update sprite facing and animation, then spawn an effect when the countdown expires. */
void update_facing_and_spawn_expired_effect(ActorItemActionEffectBody *body, ObjectPosition *position, SpriteFrameState *sprite) {
    SVECTOR delta;
    s16 facing;
    u8 *direction_frames;
    SpriteFrameState *effect_render;
    SpriteFrameState *owner;
    ObjectPosition *effect_pos;
    ObjectNodeHeader *effect;

    facing = VIEW_DIRECTION(body->facing_angle);
    if (body->direction_index != facing) {
        direction_frames = sprite->frameTable;
        if (direction_frames != 0) {
            select_indirect_table_entry(sprite, direction_frames[facing], sprite->frame_index);
        }
        body->direction_index = facing;
    }
    advance_sprite_animation_and_textures(sprite);
    body->ticks_remaining--;
    if ((s16)body->ticks_remaining <= 0) {
        effect = allocate_flagged_object_node(0x12);
        if (effect != NULL) {
            register_node(effect, project_sprite_chain);
            effect_render = effect->sprite;
            effect_render->tpage_abr = 0x20;
            effect_render->flags = effect_render->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
            effect_pos = effect->position;
            effect_pos->x.w.i = position->x.w.i;
            effect_pos->y.w.i = position->y.w.i;
            effect_pos->z.w.i = position->z.w.i;
            effect_render = effect->sprite;
            effect_render->scale_x = effect_render->scale_y = 0x1800;
            effect_render->color.c.r = effect_render->color.c.g = effect_render->color.c.b = 0x80;
            effect_render->depth_bias = sprite->depth_bias;
            effect->update_callback = update_effect_until_animation_ends;
            owner = NODE_HEADER(body)->sprite;
            if (resolve_record_orientation_or_fallback(owner->source, owner, &delta, 0) != 0) {
                effect_pos->x.w.i += delta.vx;
                effect_pos->y.w.i += delta.vy;
                effect_pos->z.w.i += delta.vz;
            }
            select_record_entry_and_value(effect->sprite, effect_sprite_sources, 0);
        }
        NODE_HEADER(body)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
