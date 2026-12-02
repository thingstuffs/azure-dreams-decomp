#ifndef TOWN_SHOP_DISPATCH_INDEXED_HANDLER_G01154_H
#define TOWN_SHOP_DISPATCH_INDEXED_HANDLER_G01154_H
/* dispatch indexed handler g01154. Shared declarations. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-weak - CL:town/func_800B47B0, CL:town/func_800B47E8. */

#include "common.h"
#include "m2c_compat.h"
#include "records/Rec_func_800B1DCC_arg0.h"

struct ObjectNodeHeader;
typedef void (*DispatchFunc)(struct ObjectNodeHeader *node);

extern DispatchFunc item_menu_page_change_handlers[];
extern DispatchFunc item_menu_entry_change_handlers[];
#include "engine/menu.h"

/* Functions defined in this translation unit. */
void dispatch_indexed_handler(struct ObjectNodeHeader *node, s32 handler_index);
void dispatch_entry_change_handler(struct ObjectNodeHeader *node, s32 handler_index);
struct ItemMenuInputObject;
void update_active_entry_and_notify_handlers(struct ItemMenuInputObject *state, s32 input);
void decrement_entry_and_notify_handlers(struct ItemMenuInputObject *state);

#endif
