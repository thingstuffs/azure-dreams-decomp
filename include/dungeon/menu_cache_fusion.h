#ifndef DUNGEON_MENU_CACHE_FUSION_H
#define DUNGEON_MENU_CACHE_FUSION_H

#include "common.h"
#include "shared/object_node.h"
#include "town/shop/storage_menu.h"

extern char *cached_fusion_need_two_message;
extern char *fusion_invalid_pair_message;
extern char *cached_fusion_confirm_message;

ObjectNodeHeader *create_cached_fusion_menu(ObjectNodeHeader *owner, s32 index);
void show_fusion_need_two(void);
void show_fusion_invalid_pair(void);
void show_fusion_confirmation(void);
struct CachedFusionMenu;
void check_fusion_close_signal(struct CachedFusionMenu *menu);
void schedule_fusion_close(ObjectNodeHeader *node);
struct CachedFusionMenu;
void poll_fusion_cancel(struct CachedFusionMenu *menu);

/* Part indices of CachedFusionResult for the three animated fusion arrows. */
enum FusionIndicatorPart {
    FUSION_PART_COUNT = 4, /* Initialize and link the origin and all three arrow parts */
};

typedef struct CachedFusionResult {
    MenuDisplayBlock blocks[FUSION_PART_COUNT];
    ItemMenuDisplayPosition vectors[FUSION_PART_COUNT];
    ItemMenuPart parts[FUSION_PART_COUNT];
    s32 phase;
    s32 tick;
} CachedFusionResult;

#include "slus/card_selection_display_data.h"

void shade_fusion_indicator(CachedFusionResult *result);
void update_fusion_indicator(CachedFusionResult *result);
s32 initialize_fusion_result_parts(CachedFusionResult *result, s32 count);
void position_fusion_indicator(CachedFusionResult *result);
void poll_fusion_confirmation(struct CachedFusionMenu *menu);
void schedule_fusion_cleanup(ObjectNodeHeader *node);

ObjectNodeHeader *create_fusion_indicator(void);

#endif
