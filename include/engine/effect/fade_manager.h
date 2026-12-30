#ifndef ENGINE_EFFECT_FADE_MANAGER_H
#define ENGINE_EFFECT_FADE_MANAGER_H

#include "common.h"
#include "shared/object_node.h"

struct ObjectPosition;
struct SpriteFrameState;
struct SpriteSourceEntry;

/* Body of the static fade-manager node. create_fade_manager_node initializes callback_node_storage (flags 0x15,
 * 0x49 words) as the node header, so this body follows it at +0x20 and the fade's position and sprite records are
 * reached through NODE_HEADER(&fade_manager_state). The node's update callback, update_fade_manager, calls step with
 * the body, position and sprite each frame; the begin and ramp steps install the next step and the black fade clears it
 * when it ends, fade_manager_step_out removes the node and a finished ramp up leaves a step that does nothing. */
typedef struct FadeManagerBody {
    /* 0x00 */ void (*step)(struct FadeManagerBody *manager, struct ObjectPosition *position,
                            struct SpriteFrameState *sprite); /* current fade step; null when idle */
    /* 0x04 */ u8 has_source; /* set to 1 by set_fade_has_source when the sprite has a source; cleared when fade_manager_step_black ends and by clear_fade_manager */
    /* 0x05 */ u8 pad_05[3];
    /* 0x08 */ struct SpriteSourceEntry *source; /* sprite source the shared fade display selects; activate_resource_and_upload stores the selected entry's value here */
} FadeManagerBody;

extern FadeManagerBody fade_manager_state;

#endif
