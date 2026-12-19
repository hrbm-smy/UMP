#ifndef __DebugUart_H__
#define __DebugUart_H__

/** -------------------------------------------------------------------------
 *
 *	@file	DebugUart.h
 *	@brief	Debug UART
 *	@author	H.Someya
 *	@date	2026/12/19 非同期I/O追加
 *	@date	2026/10/03
 *
 */
/*
MIT License

Copyright (c) 2026 Hirobumi Someya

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

/* --------------------------------------------------------------------------
 *  P U B L I C   D E F I N I T I O N S
 */

/**
 * Debug UART 有効/無効
 * 1=有効
 */
#define DEBUGUART_ENABLED (0)

/* --------------------------------------------------------------------------
 *  P U B L I C   I N T E R F A C E S
 */

#ifdef __cplusplus
extern "C"
{
#endif

    /**
     *  @brief Debug UART 初期化 @n
     *    デバッグ用UARTを初期化する。
     *  @return なし。
     */
    void DebugUart_Init(void);

#if (DEBUGUART_ENABLED == 1)
#define DEBUGUART_INIT() DebugUart_Init()
#else
#define DEBUGUART_INIT()
#endif

    /**
     *  @brief Debug UART メッセージ送信 @n
     *    メッセージを送信する。
     *    どれだけ待機が入るとかは初期バージョンでは調べていないので注意。
     *  @param message 送信するメッセージ。
     *  @return なし。
     */
    void DebugUart_Puts(const char *message);

#if (DEBUGUART_ENABLED == 1)
#define DEBUGUART_PUTS(s) DebugUart_Puts(s)
#else
#define DEBUGUART_PUTS(s)
#endif

#if (DEBUGUART_ENABLED == 1)
    /**
     *  @brief Debug UART メッセージ送信開始 @n
     *    メッセージを送信開始する。
     *    送信バッファ容量を超える部分は切り捨てる。
     *    送信中は他コアも含めて Puts と併用しないこと。
     *  @param message 送信するメッセージ。
     *  @return 非0で受付成功。
     */
    int DebugUart_Begin(const char *message);

    /**
     *  @brief Debug UART メッセージ送信完了判定 @n
     *    送信完了を判定する。
     *  @return 初回送信前または最終ビットまで送信済みなら非0。処理中は0。
     */
    int DebugUart_HasCompleted(void);

#define DEBUGUART_BEGIN(s) DebugUart_Begin(s)
#define DEBUGUART_HASCOMPLETED() DebugUart_HasCompleted()
#else
#define DEBUGUART_BEGIN(s) (0)
#define DEBUGUART_HASCOMPLETED() (1)
#endif

#ifdef __cplusplus
}
#endif

#endif
