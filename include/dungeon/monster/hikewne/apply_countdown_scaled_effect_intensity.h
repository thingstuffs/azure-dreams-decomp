#ifndef MODULE_DUNGEON_OVL_9950E8_H
#define MODULE_DUNGEON_OVL_9950E8_H

#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_moving_views.h"
#include "shared/object_flags.h"
#include "engine/node.h"
#include "engine/node/allocation.h"

/* The template effect follows its source transform as the sprite expands and fades. Both updates scale RGB by ticks
 * left divided by duration: the countdown scales 128 before decrementing, the expanding sprite 80 after it. Only the
 * expanding sprite is known to be installed (create_tracking_fade_sprite); no code was found that installs the
 * countdown, so nothing shows that source_position is set for it. */
typedef struct HikewneExpandingFadeBody {
    /* PAD: Bytes 0x00-0x95, 0x98-0xA9, 0xAC-0xAF keep the body layout.
     * Nothing uses them after the node is cleared. Observed from creation to removal with
     * grow_and_fade_tracking_sprite. */
    u8 pad_00[0x96];
    s16 ticks_left;
    u8 pad_98[0x12];
    s16 duration;
    u8 pad_AC[0x4];
    ObjectPosition *source_position;
} HikewneExpandingFadeBody;

#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "shared/object_links.h"
#include "shared/entity.h"

#include "engine/graphics/select_sprite_entry_api.h"
void grow_and_fade_tracking_sprite(HikewneExpandingFadeBody *effect, ObjectPosition *position,
                                   SpriteFrameState *sprite);
extern u8 hikewne_tracking_fade_direction_frames[8];

#endif
