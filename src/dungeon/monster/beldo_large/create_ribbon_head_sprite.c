#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/dungeon_sprite_data.h"
#include "shared/slus_callbacks.h"
#include "m2c_compat.h"
#include "engine/node.h"
#include "dungeon/effect/particle.h"
#include "slus.h"


#include "dungeon/effect/sprite/rising_entries.h"
#include "dungeon/effect/sprite/moving_entries.h"
#include "dungeon/effect/motion.h"

/* Place an additive sprite at the ribbon head using twice the first vertex offset. The ribbon index selects its
 * animation. */
void create_ribbon_head_sprite(TargetedRibbonBody *ribbon, ObjectPosition *origin, SpriteFrameState *unused_sprite) {
    ObjectPosition *position;
    SpriteFrameState *render_state;
    ObjectNodeHeader *object;

    object = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {
        object->update_callback = retire_finished_sprite_effect;
        register_node(object, project_sprite_chain);
        render_state = object->sprite;
        render_state->tpage_abr = BLEND_ADD;
        render_state->depth_bias = 0;
        render_state->flags = render_state->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        position = object->position;
        position->x.v = origin->x.v + (ribbon_vertices[ribbon->ribbon_index][0][0][0] << 0x11);
        position->y.v = origin->y.v + (ribbon_vertices[ribbon->ribbon_index][0][0][1] << 0x11);
        position->z.v = origin->z.v + (ribbon_vertices[ribbon->ribbon_index][0][0][2] << 0x11);
        render_state = object->sprite;
        render_state->scale_x = render_state->scale_y = ONE;
        render_state->color.c.r = render_state->color.c.g = render_state->color.c.b = COLOR_NEUTRAL_LEVEL;
        if (ribbon->ribbon_index == TARGET_RIBBON_RED) {
            select_record_entry_and_value(render_state, effect_sprite_sources, EFFECT_SPRITE_DEFAULT);
        }
        if (ribbon->ribbon_index == TARGET_RIBBON_GREEN) {
            select_record_entry_and_value(render_state, &moving_sprite_entries, 0);
        }
        if (ribbon->ribbon_index == TARGET_RIBBON_BLUE) {
            select_record_entry_and_value(render_state, &rising_sprite_entries, 0);
        }
    }
}
