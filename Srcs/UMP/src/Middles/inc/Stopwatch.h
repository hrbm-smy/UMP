#ifndef __Stopwatch_H__
#define __Stopwatch_H__

/** -------------------------------------------------------------------------
 *
 *	@file	Stopwatch.h
 *	@brief	Stopwatch
 *	@author	H.Someya
 *	@date	2025/05/26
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

/* --------------------------------------------------------------------------
 *  P U B L I C   I N T E R F A C E S
 */

#ifdef __cplusplus
extern "C"
{
#endif

	/**
	 * タイマ作業領域。
	 */
	typedef struct _Stopwatch_Timer
	{
		/**
		 * 計時時間に相当するカウンタ値。
		 */
		int64_t Period;
		/**
		 * 開始時カウンタ。
		 */
		int64_t Start;
	} Stopwatch_Timer;

	/**
	 *  @brief ストップウォッチを初期化する。
	 *  @return なし。
	 */
	void Stopwatch_Init(void);

	/**
	 *  @brief このモジュールを駆動する。
	 *  @return なし。
	 */
	void Stopwatch_Drive(void);

	/**
	 *  @brief ストップウォッチカウンタを取得する。
	 *    ハードウェア・タイマカウンタベースの値。
	 *    計時する場合には、Stopwatch_Timer_*を使用する。
	 *    時間との変換は、CountFor等を使用する。
	 *  @return カウンタ値。
	 */
	int64_t Stopwatch_Counter(void);

	/**
	 *  @brief ストップウォッチカウンタの周波数[Hz]を取得する。
	 *    ストップウォッチカウンタと時間の変換に使用する。
	 *  @return 周波数[Hz]。
	 */
	int64_t Stopwatch_Frequency(void);

	/**
	 *  @brief 時間[μsec]をストップウォッチカウンタに変換する。
	 *  @param usec 時間[μsec]。
	 *  @param frequency 周波数[Hz]。
	 *  @return カウンタ値。
	 */
	int64_t Stopwatch_CountForu(int64_t usec, int64_t frequency);

	/**
	 *  @brief 指定した時間[μsec]でタイマをスタートする。
	 *  @param usec 時間[μsec]。
	 *  @param timer タイマ作業領域。
	 *  @return なし。
	 */
	void Stopwatch_Timer_Startu(int64_t usec, Stopwatch_Timer *timer);

	/**
	 *  @brief タイマが指定時間経過したかを判定する。
	 *    非0で経過。
	 *  @param timer タイマ作業領域。
	 *  @return 非0で経過。
	 */
	int Stopwatch_Timer_Elapsed(const Stopwatch_Timer *timer);

#ifdef __cplusplus
}
#endif

#endif
