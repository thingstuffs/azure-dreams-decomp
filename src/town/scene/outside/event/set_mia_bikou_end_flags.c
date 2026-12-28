#include "script_symbols.h"
#include "common.h"
#include "town/player/script_flags.h"
#include "town/scene/event.h"


/* Set Ft_s07_mia_bikou_end, Ft_mia_love and Ftt_pad88. */
void set_mia_bikou_end_flags(void) {
    set_script_flag_bit(Ft_s07_mia_bikou_end);
    set_script_flag_bit(Ft_mia_love);
    set_script_flag_bit(Ftt_pad88);
}
