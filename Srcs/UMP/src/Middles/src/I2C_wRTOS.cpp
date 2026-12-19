/** -------------------------------------------------------------------------
 *
 *	@file	I2C_wRTOS.c
 *	@brief	I2C interface with RTOS
 *	@author	H.Someya
 *	@date	2025/05/22
 *
 */
/*
MIT License

Copyright (c) 2021 Hirobumi Someya

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
*/
#include "I2C_wRTOS.h"

#include <string.h>
#include "nullptr.h"

#include "common_data.h"
#include "IRQManager.h"

/* --------------------------------------------------------------------------
 *  P R I V A T E S
 */

// #define I2C_WRTOS_DEBUG (1)

#if (I2C_WRTOS_DEBUG != 0)
#include "RingedLogs.h"
#endif

/* --------------------------------------------------------------------------
 *  P U B L I C   I N T E R F A C E S
 */

/**
 *  @brief I2C interface with RTOS 初期化 @n
 *    初期化する。
 *  @param ctxt コンテキスト。
 *  @return なし。
 */
void I2C_wRTOS_Init(
	I2C_wRTOS *ctxt)
{
	if (ctxt != nullptr)
	{
		memset(ctxt, 0, sizeof(I2C_wRTOS));
	}
}

/**
 *  @brief コールバック関数。
 *  @return なし。
 */
static void I2C_wRTOS_Callback(i2c_master_callback_args_t *p_args)
{
#if (I2C_WRTOS_DEBUG == 1)
	RingedLogs_Push(0xc0010611, p_args->event, nullptr);
#endif

	I2C_wRTOS *ctxt = (I2C_wRTOS *)p_args->p_context;
	ctxt->EventOnCallback = p_args->event;
	MRw_NotifyTask(&ctxt->TaskNotification);
}

/**
 *  @brief ドライバ設定用のコンフィグレーションを構築する。
 *  @return なし。
 */
static void I2C_wRTOS_BuildConfigs(
	const I2C_wRTOS *ctxt,
	i2c_master_rate_t rate,
	iic_master_extended_cfg_t *exCfgs,
	i2c_master_cfg_t *cfgs)
{
	/** Generic configuration */
	// Identifier recognizable by implementation
	cfgs->channel = 1;
	// Device's maximum clock rate from enum i2c_rate_t
	cfgs->rate = rate;
	// The address of the slave device
	cfgs->slave = 0x00;
	// Indicates how slave fields should be interpreted
	cfgs->addr_mode = I2C_MASTER_ADDR_MODE_7BIT;
	// Interrupt priority level. Same for RXI, TXI, TEI and ERI.
	cfgs->ipl = 12;
	// Receive IRQ number
	cfgs->rxi_irq = FSP_INVALID_VECTOR;
	// Transmit IRQ number
	cfgs->txi_irq = FSP_INVALID_VECTOR;
	// Transmit end IRQ number
	cfgs->tei_irq = FSP_INVALID_VECTOR;
	// Error IRQ number
	cfgs->eri_irq = FSP_INVALID_VECTOR;

	/** DTC support */
	// DTC instance for I2C transmit.Set to NULL if unused.
	cfgs->p_transfer_tx = NULL;
	// DTC instance for I2C receive. Set to NULL if unused.
	cfgs->p_transfer_rx = NULL;

	/** Parameters to control software behavior */
	// Pointer to callback function
	cfgs->p_callback = I2C_wRTOS_Callback;
	// Pointer to the user-provided context
	cfgs->p_context = ctxt;

	/** Implementation-specific configuration */
	// Any configuration data needed by the hardware
	cfgs->p_extend = exCfgs;
}

/**
 *  @brief ドライバ設定用の拡張コンフィグレーションを構築する。
 *  @return なし。
 */
static void I2C_wRTOS_BuildExConfigs(
	i2c_master_rate_t rate,
	iic_master_extended_cfg_t *exCfgs)
{
	// Timeout Detection Time Select: Long Mode = 0 and Short Mode = 1.
	exCfgs->timeout_mode = IIC_MASTER_TIMEOUT_MODE_SHORT;
	// Allows timeouts to occur when SCL is held low.
	exCfgs->timeout_scl_low = IIC_MASTER_TIMEOUT_SCL_LOW_DISABLED;

	uint32_t clock_divisor =
		(R_FSP_SystemClockHzGet(BSP_FEATURE_SCI_CLOCK) / 48000000u) - 1;

	if (rate == I2C_MASTER_RATE_STANDARD)
	{
		// Internal Reference Clock Select
		exCfgs->clock_settings.cks_value = (uint8_t)(2 + clock_divisor);
		// High-level period of SCL clock
		exCfgs->clock_settings.brh_value = 26;
		// Low-level period of SCL clock
		exCfgs->clock_settings.brl_value = 27;
	}
	else if (rate == I2C_MASTER_RATE_FAST)
	{
		// Internal Reference Clock Select
		exCfgs->clock_settings.cks_value = (uint8_t)(0 + clock_divisor);
		// High-level period of SCL clock
		exCfgs->clock_settings.brh_value = 15;
		// Low-level period of SCL clock
		exCfgs->clock_settings.brl_value = 16;
	}
	else if (rate == I2C_MASTER_RATE_FASTPLUS)
	{
		// Internal Reference Clock Select
		exCfgs->clock_settings.cks_value = 0;
		// High-level period of SCL clock
		exCfgs->clock_settings.brh_value = 5;
		// Low-level period of SCL clock
		exCfgs->clock_settings.brl_value = 6;
	}
}

/**
 *  @brief I2C interface with RTOS デバイス初期化 @n
 *    デバイスを初期化する。
 *  @param ctxt コンテキスト。
 *  @return なし。
 */
void I2C_wRTOS_InitDevice(
	I2C_wRTOS *ctxt)
{
	if (ctxt != nullptr)
	{
		i2c_master_rate_t rate = I2C_MASTER_RATE_FASTPLUS;
		I2C_wRTOS_BuildExConfigs(
			rate,
			&ctxt->I2cExtends);
		I2C_wRTOS_BuildConfigs(
			ctxt,
			rate,
			&ctxt->I2cExtends,
			&ctxt->I2cCfgs);

		fsp_err_t fspErr = FSP_SUCCESS;

		// Setup interrupts
		if (fspErr == FSP_SUCCESS)
		{
			I2CIrqReq_t irq_req;
			irq_req.mcfg = &ctxt->I2cCfgs;
			irq_req.scfg = NULL;
			auto irqRes = IRQManager::getInstance().addPeripheral(
				IRQ_I2C_MASTER, &irq_req);
			if (!irqRes)
			{
				fspErr = FSP_ERR_ASSERTION;
			}
#if (I2C_WRTOS_DEBUG == 1)
			RingedLogs_Push(0xc0010111, fspErr, nullptr);
#endif
		}

		// Open
		if (fspErr == FSP_SUCCESS)
		{
			fspErr = R_IIC_MASTER_Open(&ctxt->I2cCtrl, &ctxt->I2cCfgs);
#if (I2C_WRTOS_DEBUG == 1)
			RingedLogs_Push(0xc0010121, fspErr, nullptr);
#endif
		}

		// Configure SDA pin
		if (fspErr == FSP_SUCCESS)
		{
			fspErr = R_IOPORT_PinCfg(
				&g_ioport_ctrl,
				BSP_IO_PORT_01_PIN_01,
				(uint32_t)(IOPORT_CFG_PULLUP_ENABLE |
						   IOPORT_CFG_DRIVE_MID |
						   IOPORT_CFG_PERIPHERAL_PIN |
						   IOPORT_PERIPHERAL_IIC));
#if (I2C_WRTOS_DEBUG == 1)
			RingedLogs_Push(0xc0010131, fspErr, nullptr);
#endif
		}

		// Configure SCL pin
		if (fspErr == FSP_SUCCESS)
		{
			fspErr = R_IOPORT_PinCfg(
				&g_ioport_ctrl,
				BSP_IO_PORT_01_PIN_00,
				(uint32_t)(IOPORT_CFG_PULLUP_ENABLE |
						   IOPORT_CFG_DRIVE_MID |
						   IOPORT_CFG_PERIPHERAL_PIN |
						   IOPORT_PERIPHERAL_IIC));
#if (I2C_WRTOS_DEBUG == 1)
			RingedLogs_Push(0xc0010141, fspErr, nullptr);
#endif
		}
	}
}

/**
 *  @brief I2C interface with RTOS 書き込み開始 @n
 *    書き込みを開始する。
 *  @param address 書き込み先デバイスアドレス。
 *  @param data 書き込みデータ。デバイスアドレス部分を除く。
 *  @param len 書き込みデータ長。デバイスアドレス部分を除く。
 *  @param restart 非0の場合、転送完了後 Restart Condition を送信する。
 *    普通に、転送完了後 Stop Condition を送信したい場合は0。
 *  @param ctxt コンテキスト。
 *  @return 成功した場合、書き込みデータ長を返す。失敗の場合は0以下。
 */
int32_t I2C_wRTOS_BeginWrite(
	uint32_t address,
	const void *data, int32_t len,
	int restart,
	I2C_wRTOS *ctxt)
{
	int32_t result = 0;

	if (ctxt != nullptr)
	{
		if ((data != nullptr) &&
			(0 < len) && (len <= I2CwRTOS_WRITE_CAP))
		{
			memcpy(&ctxt->WriteBuffer[0], data, (size_t)len);
			uint32_t wrLen = (uint32_t)len;

			fsp_err_t fspErr = FSP_SUCCESS;

			// Set slave address
			if (fspErr == FSP_SUCCESS)
			{
				fspErr = R_IIC_MASTER_SlaveAddressSet(
					&ctxt->I2cCtrl,
					address, ctxt->I2cCfgs.addr_mode);
#if (I2C_WRTOS_DEBUG == 1)
				RingedLogs_Push(0xc0010211, fspErr, nullptr);
#endif
			}

			// Write
			if (fspErr == FSP_SUCCESS)
			{
				ctxt->EventOnCallback = (i2c_master_event_t)0;
				MRw_ReadyTaskNotification(&ctxt->TaskNotification);

				fspErr = R_IIC_MASTER_Write(
					&ctxt->I2cCtrl,
					&ctxt->WriteBuffer[0], wrLen,
					(restart != 0));
#if (I2C_WRTOS_DEBUG == 1)
				RingedLogs_Push(0xc0010221, fspErr, nullptr);
#endif
			}

			if (fspErr == FSP_SUCCESS)
			{
				result = (int32_t)wrLen;
			}
		}
	}

	return result;
}

/**
 *  @brief I2C interface with RTOS 書き込み待ち @n
 *    書き込みの完了を待つ。Beginしたタスクと同じタスクである必要がある。
 *  @param waitMs 待機する時間[msec]。
 *  @param ctxt コンテキスト。
 *  @return 非0:完了した / 0:完了しなかった(タイムアウトした)、その他エラー
 */
int I2C_wRTOS_WaitWrote(
	int32_t waitMs,
	I2C_wRTOS *ctxt)
{
	int result = 0;

	if (ctxt != nullptr)
	{
		int waitRes = MRw_WaitTaskNotification(
			waitMs, &ctxt->TaskNotification);
#if (I2C_WRTOS_DEBUG == 1)
		RingedLogs_Push(0xc0010311, waitRes, nullptr);
		RingedLogs_Push(0xc0010312, ctxt->EventOnCallback, nullptr);
#endif
		if (waitRes)
		{
			if (ctxt->EventOnCallback == I2C_MASTER_EVENT_TX_COMPLETE)
			{
				result = 1;
			}
		}
	}

	return result;
}

/**
 *  @brief I2C interface with RTOS ブロッキング書き込み @n
 *    ブロッキングで書き込む。
 *  @param address 書き込み先デバイスアドレス。
 *  @param data 書き込みデータ。デバイスアドレス部分を除く。
 *  @param len 書き込みデータ長。デバイスアドレス部分を除く。
 *  @param restart 非0の場合、転送完了後 Restart Condition を送信する。
 *    普通に、転送完了後 Stop Condition を送信したい場合は0。
 *  @param waitMs 書き込みを待機する時間[msec]。
 *  @param ctxt コンテキスト。
 *  @return 成功した場合、書き込みデータ長を返す。失敗の場合は0以下。
 */
int32_t I2C_wRTOS_Write(
	uint32_t address,
	const void *data, int32_t len,
	int restart,
	int32_t waitMs,
	I2C_wRTOS *ctxt)
{
	int32_t result = 0;

	int32_t beginRes = I2C_wRTOS_BeginWrite(
		address, data, len, restart, ctxt);
	if (beginRes > 0)
	{
		int waitRes = I2C_wRTOS_WaitWrote(waitMs, ctxt);
		if (waitRes)
		{
			result = beginRes;
		}
	}

	return result;
}

/**
 *  @brief I2C interface with RTOS 読み込み開始 @n
 *    読み込みを開始する。
 *  @param address 読み込み元デバイスアドレス。
 *  @param len 読み込むデータ長。デバイスアドレス部分を除く。
 *  @param buffer 読み込んだデータの格納先。
 *  @param buffCap 読み込みデータ格納先の最大容量。
 *  @param restart 非0の場合、転送完了後 Restart Condition を送信する。
 *    普通に、転送完了後 Stop Condition を送信したい場合は0。
 *  @param ctxt コンテキスト。
 *  @return 成功した場合、読み込んだデータ長を返す。失敗の場合は0以下。
 */
int32_t I2C_wRTOS_BeginRead(
	uint32_t address,
	int32_t len,
	void *buffer, int32_t buffCap,
	int restart,
	I2C_wRTOS *ctxt)
{
	int32_t result = 0;

	if (ctxt != nullptr)
	{
		if ((buffer != nullptr) &&
			(0 < len) && (len <= buffCap))
		{
			fsp_err_t fspErr = FSP_SUCCESS;

			// Set slave address
			if (fspErr == FSP_SUCCESS)
			{
				fspErr = R_IIC_MASTER_SlaveAddressSet(
					&ctxt->I2cCtrl,
					address, ctxt->I2cCfgs.addr_mode);
#if (I2C_WRTOS_DEBUG == 1)
				RingedLogs_Push(0xc0010211, fspErr, nullptr);
#endif
			}

			if (fspErr == FSP_SUCCESS)
			{
				ctxt->EventOnCallback = (i2c_master_event_t)0;
				MRw_ReadyTaskNotification(&ctxt->TaskNotification);

#if (I2C_WRTOS_DEBUG == 1)
				RingedLogs_Push(0xc0010411, 0, nullptr);
#endif
				fspErr = R_IIC_MASTER_Read(
					&ctxt->I2cCtrl,
					(uint8_t *)buffer, (uint32_t)len,
					(restart != 0));
#if (I2C_WRTOS_DEBUG == 1)
				RingedLogs_Push(0xc0010412, fspErr, nullptr);
				RingedLogs_Push(0xc0010413, len, nullptr);
#endif
			}

			if (fspErr == FSP_SUCCESS)
			{
				result = len;
			}
		}
	}

	return result;
}

/**
 *  @brief I2C interface with RTOS 読み込み待ち @n
 *    読み込みの完了を待つ。Beginしたタスクと同じタスクである必要がある。
 *  @param waitMs 待機する時間[msec]。
 *  @param ctxt コンテキスト。
 *  @return 非0:完了した / 0:完了しなかった(タイムアウトした)、その他エラー
 */
int I2C_wRTOS_WaitRead(
	int32_t waitMs,
	I2C_wRTOS *ctxt)
{
	int result = 0;

	if (ctxt != nullptr)
	{
		int waitRes = MRw_WaitTaskNotification(
			waitMs, &ctxt->TaskNotification);
#if (I2C_WRTOS_DEBUG == 1)
		RingedLogs_Push(0xc0010511, waitRes, nullptr);
		RingedLogs_Push(0xc0010512, ctxt->EventOnCallback, nullptr);
#endif
		if (waitRes)
		{
			if (ctxt->EventOnCallback == I2C_MASTER_EVENT_RX_COMPLETE)
			{
				result = 1;
			}
		}
	}

	return result;
}

/**
 *  @brief I2C interface with RTOS ブロッキング読み込み @n
 *    ブロッキングで読み込む。
 *  @param address 読み込み元デバイスアドレス。
 *  @param len 読み込むデータ長。デバイスアドレス部分を除く。
 *  @param buffer 読み込んだデータの格納先。
 *  @param buffCap 読み込みデータ格納先の最大容量。
 *  @param restart 非0の場合、転送完了後 Restart Condition を送信する。
 *    普通に、転送完了後 Stop Condition を送信したい場合は0。
 *  @param waitMs 読み込みを待機する時間[msec]。
 *  @param ctxt コンテキスト。
 *  @return 成功した場合、読み込んだデータ長を返す。失敗の場合は0以下。
 */
int32_t I2C_wRTOS_Read(
	uint32_t address,
	int32_t len,
	void *buffer, int32_t buffCap,
	int restart,
	int32_t waitMs,
	I2C_wRTOS *ctxt)
{
	int32_t result = 0;

	int32_t beginRes = I2C_wRTOS_BeginRead(
		address, len, buffer, buffCap, restart, ctxt);
	if (beginRes > 0)
	{
		int waitRes = I2C_wRTOS_WaitRead(waitMs, ctxt);
		if (waitRes)
		{
			result = beginRes;
		}
	}

	return result;
}

/**
 *  @brief I2C interface with RTOS ブロッキング書き・読み @n
 *    ブロッキングで書き込みと読み込みを連続で行う。
 *  @param address 読み書きを行うデバイスアドレス。
 *  @param wrData 書き込みデータ。デバイスアドレス部分を除く。
 *  @param wrLen 書き込みデータ長。デバイスアドレス部分を除く。
 *  @param wrWaitMs 書き込みを待機する時間[msec]。
 *  @param rdLen 読み込むデータ長。デバイスアドレス部分を除く。
 *  @param rdBuffer 読み込んだデータの格納先。
 *  @param rdBuffCap 読み込みデータ格納先の最大容量。
 *  @param rdWaitMs 読み込みを待機する時間[msec]。
 *  @param ctxt コンテキスト。
 *  @return 成功した場合、読み込んだデータ長を返す。失敗の場合は0以下。
 */
int32_t I2C_wRTOS_WriteRead(
	uint32_t address,
	const void *wrData, int32_t wrLen,
	int32_t wrWaitMs,
	int32_t rdLen,
	void *rdBuffer, int32_t rdBuffCap,
	int32_t rdWaitMs,
	I2C_wRTOS *ctxt)
{
	int32_t result = 0;

	int32_t wrRes = I2C_wRTOS_Write(
		address, wrData, wrLen, 1, wrWaitMs, ctxt);
	if (wrRes > 0)
	{
		int32_t rdRes = I2C_wRTOS_Read(
			address, rdLen, rdBuffer, rdBuffCap, 0, rdWaitMs, ctxt);
		if (rdRes > 0)
		{
			result = rdRes;
		}
	}

	return result;
}
