#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/dungeon_sprite_data.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "shared/dungeon_moving_views.h"
#include "engine/node.h"
#include "sdk/libc.h"
#include "sdk/libgte.h"
#include "slus.h"
#include "dungeon/effect/motion.h"
#include "dungeon/effect/spell_effect.h"


/* Creates a sprite at a random point on a small ring around the origin. */
void spawn_sprite_at_random_radial_offset(ObjectPosition *origin)
{
    GameWork *scene_state;
    s32 random_value;
    s32 adjusted_random;
    SpriteFrameState *render_data;
    ObjectPosition *position;
    RadialOffsetSpriteEffectBody *effect_state;
    ObjectNodeHeader *effect;

    scene_state = &g_game_work;
    effect = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (effect != 0) {
        effect->update_callback = update_sprite_angle_and_rise;
        adjusted_random = rand();
        random_value = adjusted_random;
        effect_state = NODE_BODY(effect);
        if (random_value < 0) {
            adjusted_random = random_value + 0xFFF;
        }
        effect_state->angle = (random_value % 4096);
        render_data = effect->sprite;
        render_data->color.c.r = render_data->color.c.g = render_data->color.c.b = COLOR_NEUTRAL_LEVEL;
        select_record_entry_and_value(render_data, effect_sprite_sources, EFFECT_SPRITE_DEFAULT);
        render_data->scale_x = render_data->scale_y = ONE;
        render_data->tpage_abr |= BLEND_ADD;
        render_data->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        render_data->angle_z =
            (0 - ((rcos(effect_state->angle -
                                      scene_state->view.camera_rotation.parts.viewAngle) >> 4) << 8)) >> 8;
        register_node(effect, project_sprite_chain);
        position = effect->position;
        position->x.w.i = origin->x.w.i +
            ((rsin(effect_state->angle) * 2) >> 8);
        position->y.w.i = origin->y.w.i +
            ((rcos(effect_state->angle) * 2) >> 8);
        position->z.w.i = origin->z.w.i;
    }
}
