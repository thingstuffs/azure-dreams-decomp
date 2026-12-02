#ifndef TOWN_PLAYER_PERIODIC_ACTION_EFFECT_G00533_API_H
#define TOWN_PLAYER_PERIODIC_ACTION_EFFECT_G00533_API_H
struct TownPlayerRecord;

/* Owner declarations appended by tools/headers (append-only; the lines above are hand-kept). */
struct ObjectPosition;
struct SpriteFlagsView;
void reset_action_handler_on_flag(struct TownPlayerRecord *handler_slot, struct ObjectPosition *context, struct SpriteFlagsView *state);

#endif
