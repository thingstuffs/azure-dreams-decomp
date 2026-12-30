#ifndef TOWN_SHOP_POSITION_H
#define TOWN_SHOP_POSITION_H
/* Prototypes of the functions defined in src/town/shop/position/. */

#include "common.h"
#include "shared/town_object.h"
#include "shared/dungeon_delay_views.h"
#include "shared/entity.h"
#include "shared/item_menu.h"

struct SceneCollider;
struct MovingCollider;
struct ShopWindow;
struct SpriteFrameState;

/* position_item_menu_side_indicators.c */
void position_item_menu_side_indicators(ItemMenuPart **parts);

/* position_shop_child_elements.c */
struct ShopWindow;
void position_shop_child_elements(struct ShopWindow *window);

/* position_shop_row_widgets.c */
void position_shop_row_widgets(struct ShopWindow *menu);

/* set_display_entry_text_and_position.c */
void set_display_entry_text_and_position(ItemMenuPart *part, const char *text, s32 text_style, s16 x, s32 y);

/* set_monster_status_display_position.c */
void set_monster_status_display_position(ItemMenuPart *display, s16 x, s16 y);

/* update_item_menu_page_indicators.c */
void update_item_menu_page_indicators(ItemMenuObject *obj);

/* item_pickup_and_egg_hatching.c */
void move_slot_item_to_player_and_try_pickup(TownObjectRecord *entity, struct MovingCollider *collider,
                                             ObjectPosition *motion, struct SpriteFrameState *sprite);
void start_entity_bob(TownObjectRecord *entity, struct MovingCollider *collider, ObjectPosition *position,
                      struct SpriteFrameState *unused_sprite);
void bob_item_and_check_player_action(TownObjectRecord *entity, struct SceneCollider *collider, ObjectPosition *motion,
                                      struct SpriteFrameState *sprite);
void start_slot_entity_move_toward_view(TownObjectRecord *entity, struct SceneCollider *collider,
                                        ObjectPosition *unused_motion, struct SpriteFrameState *unused_sprite);
struct DungeonItemEntry *get_target_itemp(void);
void jitter_and_pulse_entity_scale(TownObjectRecord *entity, struct MovingCollider *collider, ObjectPosition *position,
                                   struct SpriteFrameState *sprite);
void bob_entity_and_wait_for_event(TownObjectRecord *object, struct SceneCollider *collider, ObjectPosition *position,
                                   struct SpriteFrameState *sprite);
void unlink_entity_and_set_bob_handler(TownObjectRecord *object, struct SceneCollider *unused_entry,
                                       ObjectPosition *unused_motion, struct SpriteFrameState *unused_sprite);
void create_town_monster_and_start_jitter(TownObjectRecord *entity, struct SceneCollider *unused_entry,
                                          ObjectPosition *unused_position, struct SpriteFrameState *sprite);

#endif
