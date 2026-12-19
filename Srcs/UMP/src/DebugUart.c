/** -------------------------------------------------------------------------
 *
 *	@file	DebugUart.c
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
#include "DebugUart.h"

#if (DEBUGUART_ENABLED == 1)

#include <string.h>
#include "hardware/dma.h"
#include "hardware/uart.h"
#include "pico/mutex.h"
#include "hardware/gpio.h"

/* --------------------------------------------------------------------------
 *  P R I V A T E S
 */

#define DEBUG_UART_ID uart0
#define DEBUG_UART_BAUD 115200
#define DEBUG_UART_TX_PIN 16

// PIO USB は DMA 0 を使用する。非同期送信を初めて使うときだけ確保する。
#define DEBUG_UART_DMA_CH 1
static mutex_t m_txMutex;
static bool m_dmaReady;
static char m_txBuffer[128];

static void BeginDma(const char *message, size_t len)
{
    if (!m_dmaReady)
    {
        dma_channel_claim(DEBUG_UART_DMA_CH);
        dma_channel_config config = dma_channel_get_default_config(
            DEBUG_UART_DMA_CH);
        channel_config_set_transfer_data_size(
            &config, DMA_SIZE_8);
        channel_config_set_read_increment(
            &config, true);
        channel_config_set_write_increment(
            &config, false);
        channel_config_set_dreq(
            &config,
            uart_get_dreq(DEBUG_UART_ID, true));
        dma_channel_configure(
            DEBUG_UART_DMA_CH, &config,
            &uart_get_hw(DEBUG_UART_ID)->dr, m_txBuffer, 0, false);

        m_dmaReady = true;
    }

    memcpy(m_txBuffer, message, len);

    dma_channel_transfer_from_buffer_now(
        DEBUG_UART_DMA_CH, m_txBuffer, len);
}

static bool TxIdle(void)
{
    return (!m_dmaReady || !dma_channel_is_busy(DEBUG_UART_DMA_CH)) &&
           !(uart_get_hw(DEBUG_UART_ID)->fr & UART_UARTFR_BUSY_BITS);
}

/* --------------------------------------------------------------------------
 *  P U B L I C   I N T E R F A C E S
 */

/**
 *  @brief Debug UART 初期化 @n
 *    デバッグ用UARTを初期化する。
 *  @return なし。
 */
void DebugUart_Init(void)
{
    mutex_init(&m_txMutex);
    uart_init(DEBUG_UART_ID, DEBUG_UART_BAUD);
    gpio_set_function(DEBUG_UART_TX_PIN, GPIO_FUNC_UART);
}

/**
 *  @brief Debug UART メッセージ送信 @n
 *    メッセージを送信する。
 *    どれだけ待機が入るとかは初期バージョンでは調べていないので注意。
 *  @param message 送信するメッセージ。
 *  @return なし。
 */
void DebugUart_Puts(const char *message)
{
    uart_puts(DEBUG_UART_ID, message);
}

int DebugUart_Begin(const char *message)
{
    int accepted = 0;

    // 送信データ長を調べる
    size_t len = 0;
    if (message != NULL)
    {
        len = strnlen(message, sizeof(m_txBuffer));
    }

    // 送信データ長があるなら送信
    if (len > 0)
    {
        if (mutex_try_enter(&m_txMutex, NULL))
        {
            if (TxIdle())
            {
                BeginDma(message, len);

                accepted = 1;
            }

            mutex_exit(&m_txMutex);
        }
    }

    return accepted;
}

int DebugUart_HasCompleted(void)
{
    int completed = 0;

    if (mutex_try_enter(&m_txMutex, NULL))
    {
        completed = TxIdle();

        mutex_exit(&m_txMutex);
    }

    return completed;
}

#endif // (DEBUGUART_ENABLED == 1)
