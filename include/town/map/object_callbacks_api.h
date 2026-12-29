#ifndef TOWN_MAP_OBJECT_CALLBACKS_API_H
#define TOWN_MAP_OBJECT_CALLBACKS_API_H

/* Choose the camera offset and its restore callback from player and scene state. */
struct MapSecondaryCallbackState;
void choose_view_offset_for_player_state(struct MapSecondaryCallbackState *view_state);

#endif
