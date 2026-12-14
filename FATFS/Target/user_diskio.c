#include <string.h>
#include "ff_gen_drv.h"
#include "main.h"

extern SPI_HandleTypeDef hspi1;

/* Управление пином CS карты памяти (PB10) и страховка CS дисплея (PA4) */
#define SD_CS_LOW()   do { HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET); \
                           HAL_GPIO_WritePin(GPIOB, GPIO_PIN_10, GPIO_PIN_RESET); } while(0)
#define SD_CS_HIGH()  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_10, GPIO_PIN_SET)

/* Команды протокола SD SPI */
#define CMD0    (0)       /* GO_IDLE_STATE */
#define CMD8    (8)       /* SEND_IF_COND */
#define CMD9    (9)       /* SEND_CSD */
#define CMD12   (12)      /* STOP_TRANSMISSION */
#define CMD16   (16)      /* SET_BLOCKLEN */
#define CMD17   (17)      /* READ_SINGLE_BLOCK */
#define CMD24   (24)      /* WRITE_BLOCK */
#define CMD55   (55)      /* APP_CMD */
#define CMD58   (58)      /* READ_OCR */
#define ACMD41  (0x80+41) /* SEND_OP_COND (SDC) */

static volatile DSTATUS Stat = STA_NOINIT;
static uint8_t CardType = 0; /* 0x04: SDv2, 0x08: Block addressing (SDHC/SDXC) */

static void SPI_SetSpeedSlow(void) {
	__HAL_SPI_DISABLE(&hspi1);
	MODIFY_REG(hspi1.Instance->CR1, SPI_CR1_BR, SPI_BAUDRATEPRESCALER_256); // ~281 кГц
	__HAL_SPI_ENABLE(&hspi1);
}

static void SPI_SetSpeedFast(void) {
	__HAL_SPI_DISABLE(&hspi1);
	MODIFY_REG(hspi1.Instance->CR1, SPI_CR1_BR, SPI_BAUDRATEPRESCALER_4); // 18 МГц
	__HAL_SPI_ENABLE(&hspi1);
}

/* Прямой обмен 1 байтом по регистрам SPI1 (без конфликтов с DMA дисплея) */
static uint8_t SPI_TxRx(uint8_t data) {
	CLEAR_BIT(SPI1->CR2, SPI_CR2_TXDMAEN);
	if (SPI1->SR & SPI_SR_RXNE) {
		(void) SPI1->DR;
	}
	while (!(SPI1->SR & SPI_SR_TXE))
		;
	*((__IO uint8_t*) &SPI1->DR) = data;
	while (!(SPI1->SR & SPI_SR_RXNE))
		;
	return *((__IO uint8_t*) &SPI1->DR);
}

static uint8_t SD_WaitReady(void) {
	uint32_t t = HAL_GetTick();
	do {
		if (SPI_TxRx(0xFF) == 0xFF)
			return 1;
	} while ((HAL_GetTick() - t) < 500);
	return 0;
}

static uint8_t SD_SendCmd(uint8_t cmd, uint32_t arg) {
	uint8_t res, n;

	if (cmd & 0x80) {
		cmd &= 0x7F;
		res = SD_SendCmd(CMD55, 0);
		if (res > 1)
			return res;
	}

	SD_CS_HIGH();
	SPI_TxRx(0xFF);
	SD_CS_LOW();
	SPI_TxRx(0xFF);

	SPI_TxRx(0x40 | cmd);
	SPI_TxRx((uint8_t) (arg >> 24));
	SPI_TxRx((uint8_t) (arg >> 16));
	SPI_TxRx((uint8_t) (arg >> 8));
	SPI_TxRx((uint8_t) arg);

	n = 0x01;
	if (cmd == CMD0)
		n = 0x95;
	if (cmd == CMD8)
		n = 0x87;
	SPI_TxRx(n);

	if (cmd == CMD12)
		SPI_TxRx(0xFF);

	n = 10;
	do {
		res = SPI_TxRx(0xFF);
	} while ((res & 0x80) && --n);

	return res;
}

DSTATUS USER_initialize(BYTE pdrv) {
	uint8_t n, cmd, ty, ocr[4];
	uint32_t t;

	if (pdrv != 0)
		return STA_NOINIT;

	SPI_SetSpeedSlow();
	SD_CS_HIGH();
	for (n = 0; n < 10; n++)
		SPI_TxRx(0xFF);

	ty = 0;
	if (SD_SendCmd(CMD0, 0) == 1) {
		t = HAL_GetTick();
		if (SD_SendCmd(CMD8, 0x1AA) == 1) {
			for (n = 0; n < 4; n++)
				ocr[n] = SPI_TxRx(0xFF);
			if (ocr[2] == 0x01 && ocr[3] == 0xAA) {
				while ((HAL_GetTick() - t) < 2000
						&& SD_SendCmd(ACMD41, 1UL << 30))
					;
				if ((HAL_GetTick() - t) < 2000 && SD_SendCmd(CMD58, 0) == 0) {
					for (n = 0; n < 4; n++)
						ocr[n] = SPI_TxRx(0xFF);
					ty = (ocr[0] & 0x40) ? (0x04 | 0x08) : 0x04;
				}
			}
		} else {
			cmd = (SD_SendCmd(ACMD41, 0) <= 1) ? ACMD41 : 1;
			while ((HAL_GetTick() - t) < 2000 && SD_SendCmd(cmd, 0))
				;
			if ((HAL_GetTick() - t) >= 2000 || SD_SendCmd(CMD16, 512) != 0)
				ty = 0;
			else
				ty = 0x02;
		}
	}
	CardType = ty;
	SD_CS_HIGH();
	SPI_TxRx(0xFF);
	SPI_SetSpeedFast();

	if (ty)
		Stat &= ~STA_NOINIT;
	else
		Stat = STA_NOINIT;

	return Stat;
}

DSTATUS USER_status(BYTE pdrv) {
	if (pdrv != 0)
		return STA_NOINIT;
	return Stat;
}

DRESULT USER_read(BYTE pdrv, BYTE *buff, DWORD sector, UINT count) {
	if (pdrv != 0 || !count)
		return RES_PARERR;
	if (Stat & STA_NOINIT)
		return RES_NOTRDY;
	if (!(CardType & 0x08))
		sector *= 512;

	while (count) {
		if (SD_SendCmd(CMD17, sector) == 0) {
			uint32_t t = HAL_GetTick();
			uint8_t token;
			do {
				token = SPI_TxRx(0xFF);
			} while (token == 0xFF && (HAL_GetTick() - t) < 200);
			if (token == 0xFE) {
				for (uint16_t i = 0; i < 512; i++) {
					buff[i] = SPI_TxRx(0xFF);
				}
				SPI_TxRx(0xFF);
				SPI_TxRx(0xFF);
			} else {
				break;
			}
		} else {
			break;
		}
		if (CardType & 0x08)
			sector++;
		else
			sector += 512;
		buff += 512;
		count--;
	}
	SD_CS_HIGH();
	SPI_TxRx(0xFF);
	return count ? RES_ERROR : RES_OK;
}

#if _USE_WRITE == 1
DRESULT USER_write(BYTE pdrv, const BYTE *buff, DWORD sector, UINT count) {
	if (pdrv != 0 || !count)
		return RES_PARERR;
	if (Stat & STA_NOINIT)
		return RES_NOTRDY;
	if (!(CardType & 0x08))
		sector *= 512;

	while (count) {
		if (SD_SendCmd(CMD24, sector) == 0 && SD_WaitReady()) {
			SPI_TxRx(0xFE);
			for (uint16_t i = 0; i < 512; i++) {
				SPI_TxRx(buff[i]);
			}
			SPI_TxRx(0xFF);
			SPI_TxRx(0xFF);
			if ((SPI_TxRx(0xFF) & 0x1F) != 0x05)
				break;
			if (!SD_WaitReady())
				break;
		} else {
			break;
		}
		if (CardType & 0x08)
			sector++;
		else
			sector += 512;
		buff += 512;
		count--;
	}
	SD_CS_HIGH();
	SPI_TxRx(0xFF);
	return count ? RES_ERROR : RES_OK;
}
#endif

#if _USE_IOCTL == 1
DRESULT USER_ioctl(BYTE pdrv, BYTE cmd, void *buff) {
	DRESULT res = RES_ERROR;
	uint8_t csd[16];
	DWORD csize;

	if (pdrv != 0)
		return RES_PARERR;
	if (Stat & STA_NOINIT)
		return RES_NOTRDY;

	switch (cmd) {
	case CTRL_SYNC:
		SD_CS_LOW();
		if (SD_WaitReady())
			res = RES_OK;
		break;
	case GET_SECTOR_COUNT:
		if (SD_SendCmd(CMD9, 0) == 0) {
			uint32_t t = HAL_GetTick();
			uint8_t token;
			do {
				token = SPI_TxRx(0xFF);
			} while (token == 0xFF && (HAL_GetTick() - t) < 200);
			if (token == 0xFE) {
				for (uint8_t i = 0; i < 16; i++) {
					csd[i] = SPI_TxRx(0xFF);
				}
				SPI_TxRx(0xFF);
				SPI_TxRx(0xFF);
				if ((csd[0] >> 6) == 1) {
					csize = csd[9] + ((DWORD) csd[8] << 8)
							+ ((DWORD) (csd[7] & 63) << 16) + 1;
					*(DWORD*) buff = csize << 10;
					res = RES_OK;
				}
			}
		}
		break;
	case GET_BLOCK_SIZE:
		*(DWORD*) buff = 128;
		res = RES_OK;
		break;
	default:
		res = RES_PARERR;
	}
	SD_CS_HIGH();
	SPI_TxRx(0xFF);
	return res;
}
#endif

Diskio_drvTypeDef USER_Driver = { USER_initialize, USER_status, USER_read,
#if _USE_WRITE == 1
		USER_write,
#endif
#if _USE_IOCTL == 1
		USER_ioctl,
#endif
		};
