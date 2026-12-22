#include "dungeon/effect/sprite/fading_entries.h"
#include "shared/object_node.h"
#include "slus.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"

#include "common.h"


#include "shared/sprite_source.h"
#include "dungeon/system.h"

/* Creates a colored effect at the source position and optionally plays a sound. */
#include "dungeon/effect/shade.h"
#include "dungeon/effect/particle.h"

void create_colored_effect_with_sound(ObjectNodeHeader *source, s32 color, unsigned short sound_id)
{
    DungeonGlobalStatus *effect_state;
    s32 *color_ptr;
    s32 sound;
    s32 packed_color;
    SpriteFrameState *render_flags;
    SpriteFrameState *render_data;
    TimedParticleEmitter *effect_data;
    void *sprite_data;
    ObjectNodeHeader *effect;
    ObjectPosition *position;
    color_ptr = &color;
    effect = allocate_flagged_object_node(0x12);
    if (effect != 0) {
        effect_data = NODE_BODY(effect);
        effect_data->anchor = source;
        effect->update_callback = &emit_particles_until_expired;
        effect_data->lifetime = 0x1E;
        render_flags = effect->sprite;
        render_flags->tpage_abr = 0x20;
        render_flags->flags = (u16) (render_flags->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
        position = effect->position;
        position->x.w.i = (u16) source->position->x.w.i;
        position->y.w.i = (u16) source->position->y.w.i;
        position->z.w.i = (u16) source->position->z.w.i;
        render_data = effect->sprite;
        render_data->color.c.b = 0x80;
        render_data->color.c.g = 0x80;
        render_data->color.c.r = 0x80;
        packed_color = *color_ptr;
        render_data->scale_y = ONE;
        render_data->scale_x = ONE;
        render_data->color.word = packed_color;
        effect_data->color = packed_color;
        render_data->clut = 0x7DCE;
        sprite_data = fading_sprite_entries;
        render_data->flags = (u16) (render_data->flags | SPRITE_OWN_CLUT);
        select_record_entry_and_value(render_data, sprite_data, 0);
        sound = sound_id & 0xFFFF;
        if (sound != 0) {
            play_sound_if_enabled(sound);
        }
        effect_state = &g_dungeon_status;
        effect_state->activity_counts.parts.pending_action_count = (u16) (((effect_state->activity_counts.parts.pending_action_count)) + 1);
    }
}
