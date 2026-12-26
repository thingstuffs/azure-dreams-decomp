#include "town/scene/state_data.h"
#include "shared/game_work.h"


/* What is said before the price of the ordered dish. */
s32 get_selected_row_field_10(void)
{
    return restaurant_dishes[selected_dish_index].price_lead_in;
}
