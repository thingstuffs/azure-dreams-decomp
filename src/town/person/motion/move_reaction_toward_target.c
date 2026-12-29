#include "common.h"
#include "shared/game_work.h"
#include "slus.h"
#include "town/person.h"

#include "shared/object_node.h"
#include "town/person/motion.h"

/* Move the person halfway to the player each tick; when the timer ends, start easing it back to its origin and play a
 * sound. */
void move_reaction_toward_target(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite)
{
    GameWork *game = &g_game_work;

    if (object->timer == 8) {
        game->view.unk_08C = 0x10;
    }

    object->timer--;
    if (object->timer <= 0) {
        start_reaction_ease_to_target(object, position, sprite, game);
        SD_Call(AUDIO_TOWN_REACTION_RETURN);
        return;
    }

    position->x.w.i += (-position->x.w.i + scene_object_list_anchor.position->x.w.i) / 2;
    position->y.w.i += (-position->y.w.i + scene_object_list_anchor.position->y.w.i) / 2;
    position->z.w.i += (-position->z.w.i + scene_object_list_anchor.position->z.w.i) / 2;
}
