#include "town/map/yorozu_props.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "town/map/effect.h"

/* Returns without performing any work. */
void noop_secondary_effect_callback(TownObjectRecord *unused_object, ObjectPosition *unused_position,
                                    struct SpriteFrameState *unused_sprite) {}
