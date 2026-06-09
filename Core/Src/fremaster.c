#include "fremaster.h"

HAL_StatusTypeDef dbg_tx_status;
bool dbg_ok;
uint8_t dbg_resp[8];
uint8_t dbg_frame[11];

static void flush_rx(void)
{
	volatile uint32_t sr = USART1->SR;
	volatile uint32_t dr = USART1->DR;
	(void) sr;
	(void) dr;
	huart1.ErrorCode = HAL_UART_ERROR_NONE;
	huart1.RxState = HAL_UART_STATE_READY;
}

static uint8_t recv(uint8_t *buf, uint8_t maxlen) {
	uint8_t n = 0;
	while (n < maxlen) {
		if (HAL_UART_Receive(&huart1, &buf[n], 1, 100) != HAL_OK)
			break;
		n++;
	}
	return n;
}

uint8_t FM_Checksum(const uint8_t *data, uint8_t len) {
	uint8_t sum = 0;
	for (uint8_t i = 0; i < len; i++)
		sum += data[i];
	return (0x100 - sum) & 0xFF;
}

void FM_BuildSpeedFrame(uint8_t *out, float kmh) {
	uint16_t val = (uint16_t) (kmh * 10.0f + 0.5f);
	out[0] = 0x2B;
	out[1] = 0x05;
	out[2] = 0x07;
	out[3] = 0x02;
	out[4] = 0xC2;
	out[5] = 0x0A;
	out[6] = 0x00;
	out[7] = 0x00;
	out[8] = val & 0xFF;
	out[9] = (val >> 8) & 0xFF;
	out[10] = FM_Checksum(&out[1], 9);
}


bool FM_SetSpeed(float kmh) {
	FM_BuildSpeedFrame(dbg_frame, kmh);
	dbg_tx_status = HAL_UART_Transmit(&huart1, dbg_frame, 11, 100);
	flush_rx();
	uint8_t rlen = recv(dbg_resp, sizeof(dbg_resp));
	dbg_ok = (rlen >= 2 && dbg_resp[0] == 0x2B && dbg_resp[1] == 0x00);
	return dbg_ok;
}

float FM_ReadSpeed(void) {
	/* speed param address = 0x0AC2, checksum = (0x100 - (04+05+02+C2+0A+00+00)) & 0xFF */
	uint8_t frame[] = { 0x2B, 0x04, 0x05, 0x02, 0xC2, 0x0A, 0x00, 0x00, 0x29 };
	dbg_tx_status = HAL_UART_Transmit(&huart1, frame, sizeof(frame), 100);
	flush_rx();
	uint8_t rlen = recv(dbg_resp, sizeof(dbg_resp));
	if (rlen >= 4 && dbg_resp[0] == 0x2B && dbg_resp[1] == 0x00) {
		uint16_t val = dbg_resp[2] | ((uint16_t) dbg_resp[3] << 8);
		return val / 10.0f;
	}
	return -1.0f;
}

bool FM_Heartbeat(void) {
	uint8_t frame[] = { 0x2B, 0xC0, 0x40 };
	dbg_tx_status = HAL_UART_Transmit(&huart1, frame, sizeof(frame), 100);
	flush_rx();
	uint8_t rlen = recv(dbg_resp, sizeof(dbg_resp));
	dbg_ok = (rlen > 0 && dbg_resp[0] == 0x2B);
	return dbg_ok;
}
