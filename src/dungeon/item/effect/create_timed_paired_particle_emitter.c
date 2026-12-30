#include "shared/entity.h"
#include "common.h"
#include "dungeon/item.h"
#include "shared/object_node.h"
#include "shared/dungeon_status.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/item/effect.h"
#include "dungeon/system.h"
#include "engine/node.h"


#include "dungeon/effect/screen.h"
#include "dungeon/effect/screen/menu.h"
#include "dungeon/data.h"
#include "shared/audio_commands.h"

/*
 * Draws the effect initialization ellipse and starts a 64-tick particle emitter at the source
 * position.
 */
void create_timed_paired_particle_emitter(ObjectPosition *origin, s32 center_color, ActorRecord *actor)
{
    GpuRectBuffer texture_rect;
    ObjectNodeHeader *object;
    ObjectPosition *position;
    PairedParticleEmitterState *emitter;
    s32 *color;
    u16 component_x;
    u16 component_y;
    u16 component_z;

    object = allocate_list_node(NODE_SPRITE | NODE_EVICTABLE, &scene_object_list_anchor.next);
    if (object == NULL) {
        return;
    }

    color = &dungeon_ellipse_parameters.center_color.word;
    *color = center_color;
    texture_rect.words[0] = RECT_WORD(0x340, 0x100);
    texture_rect.words[1] = RECT_WORD(0x20, 0x20);
    draw_textured_ellipse(&dungeon_ellipse_parameters, &texture_rect, ELLIPSE_CLEAR_RECT, ELLIPSE_OPAQUE);

    emitter = NODE_BODY(object);
    emitter->ticks_left = 0x40;
    object->update_callback = tick_paired_particle_emitter;
    position = object->position;
    component_x = origin->x.w.i;
    position->x.w.i = component_x;
    emitter->source_x = component_x;
    component_y = origin->y.w.i;
    position->y.w.i = component_y;
    emitter->source_y = component_y;
    component_z = origin->z.w.i;
    position->z.w.i = component_z;
    emitter->source_z = component_z;
    emitter->origin = origin;
    emitter->source_actor = actor;
    play_sound_if_enabled(AUDIO_ITEM_BENEFIT);
    (&g_dungeon_status)->activity_counts.parts.pending_action_count++;
}
