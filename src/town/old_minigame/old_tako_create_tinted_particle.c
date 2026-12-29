#include "common.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "town/scene/object.h"
#include "town/scene/score_sprite_data.h"
#include "town/devkit/old_minigame_imports.h"
#include "town/scene/motion.h"
#include "town/minigame/effect.h"



/* Spawn a tinted particle at the supplied position. Neutral gray and 0xF0F0F0 are translucent. The latter also uses
 * quarter-additive blending and rises initially. */
void old_tako_create_tinted_particle(s32 color, s32 x, s32 y, s32 z) {
    SpriteFrameState *render_data;
    ObjectNodeHeader *object;
    void *source;

    object = allocate_flagged_object_node_800373DC(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);
    if (object != NULL) {
        object->update_callback = old_tako_update_tinted_particle;
        register_node_8003BC18(object, project_sprite_chain_8003C558);
        render_data = object->sprite;
        object->position->x.v = x;
        object->position->y.v = y;
        object->position->z.v = z;
        render_data->scale_x = render_data->scale_y = ONE;
        render_data->frame_entry = colored_object_sprite_frames;
        source = colored_object_sprite_frames_source_alias[0];
        render_data->frame_index = 0;
        render_data->frame_ticks = 0;
        render_data->color.word = color;
        render_data->source = source;
        if (color == COLOR_NEUTRAL) {
            render_data->flags = render_data->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        } else if (color == TAKO_RISING_PARTICLE_COLOR) {
            render_data->tpage_abr = BLEND_ADD_QUARTER;
            object->position->velocity_z.v = WORLD_UNITS(-16);
            render_data->flags = render_data->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        }
    }
}
