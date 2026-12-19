#ifndef __I2C_wRTOS_H__
#define __I2C_wRTOS_H__

/** -------------------------------------------------------------------------
 *
 *	@file	I2C_wRTOS.h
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

#include <stdint.h>
#include "r_iic_master.h"
#include "MRw_TaskNotifications.h"

/* --------------------------------------------------------------------------
 *  P U B L I C   D E F I N I T I O N S
 */

/**
 * 書き込み最大データ長。
 */
#define I2CwRTOS_WRITE_CAP (255)
/**
 * 読み出し最大データ長。
 */
#define I2CwRTOS_READ_CAP (255)

/* --------------------------------------------------------------------------
 *  P U B L I C   I N T E R F A C E S
 */

#ifdef __cplusplus
extern "C"
{
#endif

	/**
	 * I2C interface with RTOS コンテキスト。
	 */
	typedef struct
	{
		/**
		 * I2Cコントロールブロック。
		 */
		iic_master_instance_ctrl_t I2cCtrl;
		/**
		 * I2Cコンフィグレーション。
		 */
		i2c_master_cfg_t I2cCfgs;
		/**
		 * I2C拡張コンフィグレーション。
		 */
		iic_master_extended_cfg_t I2cExtends;

		/**
		 * コールバックイベント。
		 */
		i2c_master_event_t EventOnCallback;
		/**
		 * タスク通知コンテキスト。
		 */
		MRw_TaskNotification TaskNotification;

		/**
		 * 書き込みバッファ。
		 */
		uint8_t WriteBuffer[I2CwRTOS_WRITE_CAP];
		/**
		 * 読み込みバッファ。
		 */
		uint8_t ReadBuffer[I2CwRTOS_READ_CAP];
	} I2C_wRTOS;

	/**
	 *  @brief I2C interface with RTOS 初期化 @n
	 *    初期化する。
	 *  @param ctxt コンテキスト。
	 *  @return なし。
	 */
	void I2C_wRTOS_Init(
		I2C_wRTOS *ctxt);

	/**
	 *  @brief I2C interface with RTOS デバイス初期化 @n
	 *    デバイスを初期化する。
	 *  @param ctxt コンテキスト。
	 *  @return なし。
	 */
	void I2C_wRTOS_InitDevice(
		I2C_wRTOS *ctxt);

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
		I2C_wRTOS *ctxt);

	/**
	 *  @brief I2C interface with RTOS 書き込み待ち @n
	 *    書き込みの完了を待つ。Beginしたタスクと同じタスクである必要がある。
	 *  @param waitMs 待機する時間[msec]。
	 *  @param ctxt コンテキスト。
	 *  @return 非0:完了した / 0:完了しなかった(タイムアウトした)、その他エラー
	 */
	int I2C_wRTOS_WaitWrote(
		int32_t waitMs,
		I2C_wRTOS *ctxt);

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
		I2C_wRTOS *ctxt);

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
		I2C_wRTOS *ctxt);

	/**
	 *  @brief I2C interface with RTOS 読み込み待ち @n
	 *    読み込みの完了を待つ。Beginしたタスクと同じタスクである必要がある。
	 *  @param waitMs 待機する時間[msec]。
	 *  @param ctxt コンテキスト。
	 *  @return 非0:完了した / 0:完了しなかった(タイムアウトした)、その他エラー
	 */
	int I2C_wRTOS_WaitRead(
		int32_t waitMs,
		I2C_wRTOS *ctxt);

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
		I2C_wRTOS *ctxt);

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
		I2C_wRTOS *ctxt);

#ifdef __cplusplus
}
#endif

#endif
