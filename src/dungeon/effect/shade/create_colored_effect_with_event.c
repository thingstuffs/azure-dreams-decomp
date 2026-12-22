#include "dungeon/effect/sprite/fading_entries.h"
#include "shared/object_node.h"
#include "slus.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"

#include "common.h"
#include "dungeon/effect/shade.h"
#include "dungeon/effect/particle.h"


#include "shared/sprite_source.h"
#include "dungeon/system.h"

/* Creates a colored effect at the source object's position. */
void create_colored_effect_with_event(ObjectNodeHeader *source, s32 color, unsigned short event_id)
{
    DungeonGlobalStatus *effect_state;
    s32 *color_ptr;
    s32 event_code;
    s32 effect_color;
    SpriteFrameState *render_setup;
    SpriteFrameState *render_data;
    TimedParticleEmitter *effect_data;
    void *render_params;
    ObjectNodeHeader *effect;
    ObjectPosition *position;
    color_ptr = &color;
    effect = allocate_flagged_object_node(0x12);
    if (effect != 0) {
        effect_data = NODE_BODY(effect);
        effect_data->anchor = source;
        effect->update_callback = &emit_randomized_relative_particles;
        effect_data->lifetime = 0x32;
        render_setup = effect->sprite;
        render_setup->tpage_abr = 0x20;
        render_setup->flags = (u16) (render_setup->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
        position = effect->position;
        position->x.w.i = (u16) source->position->x.w.i;
        position->y.w.i = (u16) source->position->y.w.i;
        position->z.w.i = (u16) source->position->z.w.i;
        render_data = effect->sprite;
        render_data->color.c.b = 0x80;
        render_data->color.c.g = 0x80;
        render_data->color.c.r = 0x80;
        effect_color = *color_ptr;
        render_data->scale_y = ONE;
        render_data->scale_x = ONE;
        render_data->color.word = effect_color;
        effect_data->color = effect_color;
        render_data->clut = 0x7DCE;
        render_params = fading_sprite_entries;
        render_data->flags = (u16) (render_data->flags | SPRITE_OWN_CLUT);
        select_record_entry_and_value(render_data, render_params, 0);
        event_code = event_id & 0xFFFF;
        if (event_code != 0) {
            play_sound_if_enabled(event_code);
        }
        effect_state = &g_dungeon_status;
        effect_state->activity_counts.parts.pending_action_count = (u16) (((effect_state->activity_counts.parts.pending_action_count)) + 1);
    }
}
