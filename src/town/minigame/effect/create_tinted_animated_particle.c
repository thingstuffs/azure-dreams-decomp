#include "shared/object_node.h"
#include "town/minigame.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/slus_callbacks.h"
#include "engine/node.h"
#include "town/minigame/effect.h"
#include "town/data.h"




/* Creates a sprite at the given position and applies color-specific settings. */
void create_tinted_animated_particle(s32 color, s32 x, s32 y, s32 z)
{
    void *resource_word;
    SpriteFrameState *sprite;
    SpriteFrameState *sprite_alias;
    ObjectNodeHeader *object;
    object = allocate_flagged_object_node(0x136);
    if (object != 0) {
        object->update_callback = fade_falling_particle_until_done;
        register_node(object, project_sprite_chain);
        sprite = object->sprite;
        (object->position)->x.v = x;
        (object->position)->y.v = y;
        (object->position)->z.v = z;
        sprite->scale_y = 0x1000;
        sprite->scale_x = 0x1000;
        sprite->frame_entry = &map_animation_sprite_entries;
        resource_word = map_animation_sprite_entries[0].source;
        sprite->frame_index = 0;
        sprite->frame_ticks = 0;
        sprite->color.word = color;
        sprite_alias = sprite;
        sprite_alias->source = resource_word;
        if (color == 0x808080) {
            sprite->flags = (u16) ((sprite->flags) | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
        } else if (color == 0xF0F0F0) {
            sprite->tpage_abr = 0x60;
            (object->position)->velocity_z.v = 0xFFF00000;
            sprite->flags = (u16) ((sprite->flags) | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
        }
    }
}
