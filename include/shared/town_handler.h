#ifndef SHARED_TOWN_HANDLER_H
#define SHARED_TOWN_HANDLER_H
struct TownPlayerRecord;
extern struct TownPlayerRecord town_player_record;
struct ObjectPosition;
struct SpriteFrameState;

/* The helpers set the third argument's sprite frame from the player's mode and view-relative facing, then extend
 * its frame timer. */
void dispatch_selected_entry_if_nonzero(unsigned char **entries, struct TownPlayerRecord *player,
                                        struct SpriteFrameState *sprite);
void set_sprite_mode_direction_frames(unsigned char **entries, struct TownPlayerRecord *selector,
                                      struct SpriteFrameState *sprite);
void store_entry_and_set_frame(unsigned char *frames, struct TownPlayerRecord *player, struct SpriteFrameState *sprite);
void set_sprite_frame_by_view_angle(unsigned char *sourceBytes, int facing, struct SpriteFrameState *sprite);

void begin_town_player_carry(struct TownPlayerRecord *player, struct ObjectPosition *unused_position,
                             struct SpriteFrameState *sprite);
void begin_town_player_fall(struct TownPlayerRecord *player, struct ObjectPosition *unused_position,
                            struct SpriteFrameState *sprite);

#endif
