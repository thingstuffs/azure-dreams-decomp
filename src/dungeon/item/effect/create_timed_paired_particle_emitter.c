#include "shared/entity.h"
#include "common.h"
#include "dungeon/item.h"
#include "shared/object_node.h"
#include "shared/dungeon_status.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/item/effect.h"
#include "dungeon/system.h"
#include "engine/node.h"


   /* (void *)temp in create_timed_paired_particle_emitter */

#include "dungeon/effect/screen.h"
#include "dungeon/effect/screen/menu.h"
#include "dungeon/data.h"

/*
 * Draws the effect initialization ellipse and starts a 64-tick particle emitter at the source
 * position.
 */
void create_timed_paired_particle_emitter(ObjectPosition *origin, s32 effect_param, ActorRecord *actor)
{
    GpuRectBuffer effect_init;
    ObjectNodeHeader *object;
    ObjectPosition *components;
    PairedParticleEmitterState *state;
    s32 *color;
    u16 component_x;
    u16 component_y;
    u16 component_z;

    object = allocate_list_node(NODE_SPRITE | NODE_EVICTABLE, &scene_object_list_anchor.next);
    if (object == NULL) {
        return;
    }

    color = &dungeon_ellipse_parameters.center_color.word;
    *color = effect_param;
    effect_init.words[0] = RECT_WORD(0x340, 0x100);
    effect_init.words[1] = RECT_WORD(0x20, 0x20);
    draw_textured_ellipse(&dungeon_ellipse_parameters, &effect_init, 1, 0);

    state = NODE_BODY(object);
    state->count = 0x40;
    object->update_callback = tick_paired_particle_emitter;
    components = object->position;
    component_x = origin->x.w.i;
    components->x.w.i = component_x;
    state->source_x = component_x;
    component_y = origin->y.w.i;
    components->y.w.i = component_y;
    state->source_y = component_y;
    component_z = origin->z.w.i;
    components->z.w.i = component_z;
    state->source_z = component_z;
    state->data = origin;
    state->meta = actor;
    play_sound_if_enabled(0x702);
    (&g_dungeon_status)->activity_counts.parts.pending_action_count++;
}
