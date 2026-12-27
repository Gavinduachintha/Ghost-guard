#ifndef UI_HUD_H
#define UI_HUD_H

#include <stdbool.h>
#include "sensors.h"

void UI_Init(void);
bool UI_CheckButtonAndSwitch(void);
void UI_Render(const sensor_state_t *state, bool env_updated);

#endif /* UI_HUD_H */
