#ifndef FREMASTER_H
#define FREMASTER_H

#include "usart.h"
#include <stdint.h>
#include <stdbool.h>

extern HAL_StatusTypeDef dbg_tx_status;
extern bool dbg_ok;
extern uint8_t dbg_resp[8];
extern uint8_t dbg_frame[11];

uint8_t FM_Checksum(const uint8_t *data, uint8_t len);
void FM_BuildSpeedFrame(uint8_t *out, float kmh);
bool FM_SetSpeed(float kmh);
float FM_ReadSpeed(void);
bool FM_Heartbeat(void);

#endif
