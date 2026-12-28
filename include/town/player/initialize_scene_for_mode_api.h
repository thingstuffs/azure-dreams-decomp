#ifndef TOWN_PLAYER_INITIALIZE_SCENE_FOR_MODE_API_H
#define TOWN_PLAYER_INITIALIZE_SCENE_FOR_MODE_API_H

struct TownPlayerRecord;
struct ObjectPosition;
struct SpriteFrameState;

void update_player_camera_turn_and_sprite(struct TownPlayerRecord *player, struct ObjectPosition *motion, struct SpriteFrameState *sprite);

/* Functions and data declared for other files. */
struct ObjectPosition;
struct SpriteFrameState;
struct TownPlayerRecord;

#endif
