#include "common.h"
#include "town/minigame/object.h"
#include "town/data.h"

#include "sdk/libc.h"
#include "engine/text.h"
#include "town/minigame.h"

// Clamp the value to 999999 and format it into the text buffer.
void format_pickup_reward_total(TextGlyphBody *text_value, struct ObjectPosition *unused_position,
                                struct SpriteFrameState *unused_sprite) {
    if (pickup_reward_total[0] > 0xF423F) {
        pickup_reward_total[0] = 0xF423F;
    }

    format_decimal_field_space_padded(pickup_reward_total[0], strlen(text_value->text) - 1,
                                      text_value->text);
}
