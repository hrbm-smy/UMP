#ifndef __UartDebug_H__
#define __UartDebug_H__

/** -------------------------------------------------------------------------
 *
 *	@file	UartDebug.h
 *	@brief	Debugging with UART
 *	@author	H.Someya
 *	@date	2025/05/23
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

/* --------------------------------------------------------------------------
 *  P U B L I C   D E F I N I T I O N S
 */

/**
 * UARTデバッグ有効
 */
#define UARTDEBUG_ENABLE (1)

/* --------------------------------------------------------------------------
 *  P U B L I C   I N T E R F A C E S
 */

#ifdef __cplusplus
extern "C"
{
#endif

	/**
	 *  @brief UARTデバッグ 開始 @n
	 *    UARTデバッグを開始する。
	 *  @param baudrate ボーレート。
	 *  @return なし。
	 */
	void UartDebug_Begin(
		uint32_t baudrate);

	/**
	 *  @brief UARTデバッグ メッセージ送信 @n
	 *    文字列メッセージを送信する。
	 *  @param msg メッセージ。
	 *  @return なし。
	 */
	void UartDebug_PrintLn(
		const char *msg);

#ifdef __cplusplus
}
#endif

#endif
