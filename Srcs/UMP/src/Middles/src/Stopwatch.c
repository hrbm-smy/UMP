/** -------------------------------------------------------------------------
 *
 *	@file	Stopwatch.c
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
#include "Stopwatch.h"

#include "bits.h"
#include "IntMask.h"
#include "Ipl.h"
#include "nullptr.h"
#include <Arduino.h>

/* --------------------------------------------------------------------------
 *  P R I V A T E S
 */

static int64_t m_expandedCounter;

/* --------------------------------------------------------------------------
 *  P U B L I C   I N T E R F A C E S
 */

/**
 *  @brief ストップウォッチを初期化する。
 *  @return なし。
 */
void Stopwatch_Init(void)
{
	// コンテキストを初期化
	m_expandedCounter = 0;
}

/**
 *  @brief このモジュールを駆動する。
 *  @return なし。
 */
void Stopwatch_Drive(void)
{
	// カウンタをアップデート
	Stopwatch_Counter();
}

/**
 *  @brief ストップウォッチカウンタを取得する。
 *    ハードウェア・タイマカウンタベースの値。
 *    計時する場合には、Stopwatch_Timer_*を使用する。
 *    時間との変換は、CountFor等を使用する。
 *  @return カウンタ値。
 */
int64_t Stopwatch_Counter(void)
{
	int64_t counter = 0;

	// 割り込み禁止
	IntMask im;
	if (IntMask_Mask(IplMax(), &im))
	{
		// カウンタ読み取り、拡張ビット部分を更新
		uint32_t current = micros();
		uint32_t lastL = BITS3100(m_expandedCounter); // 下位32ビット
		int64_t lastH = BITS6332(m_expandedCounter);  // 上位32ビット
		if (current >= lastL)
		{
			// 普通に増えている場合はそのまま採用する
		}
		else
		{
			// 減った場合をラウンドアップとして上位を増やす
			lastH += 1;
		}
		m_expandedCounter = (int64_t)FORM64BITS(lastH, current);
		counter = m_expandedCounter;

		// 割り込みレベル戻す
		IntMask_Restore(&im);
	}

	return counter;
}

/**
 *  @brief ストップウォッチカウンタの周波数[Hz]を取得する。
 *    ストップウォッチカウンタと時間の変換に使用する。
 *  @return 周波数[Hz]。
 */
int64_t Stopwatch_Frequency(void)
{
	// micros()
	return 1000000LL;
}

/**
 *  @brief 時間[μsec]をストップウォッチカウンタに変換する。
 *  @param usec 時間[μsec]。
 *  @param frequency 周波数[Hz]。
 *  @return カウンタ値。
 */
int64_t Stopwatch_CountForu(int64_t usec, int64_t frequency)
{
	int64_t result = (usec * frequency) / 1000000LL;
	return result;
}

/**
 *  @brief 指定した時間[μsec]でタイマをスタートする。
 *  @param usec 時間[μsec]。
 *  @param timer タイマ作業領域。
 *  @return なし。
 */
void Stopwatch_Timer_Startu(int64_t usec, Stopwatch_Timer *timer)
{
	if (nullptr != timer)
	{
		int64_t freq = Stopwatch_Frequency();
		timer->Period = Stopwatch_CountForu(usec, freq);
		timer->Start = Stopwatch_Counter();
	}
}

/**
 *  @brief タイマが指定時間経過したかを判定する。
 *    非0で経過。
 *  @param timer タイマ作業領域。
 *  @return 非0で経過。
 */
int Stopwatch_Timer_Elapsed(const Stopwatch_Timer *timer)
{
	int result = 0;
	if (nullptr != timer)
	{
		int64_t current = Stopwatch_Counter();
		int64_t elapsed = current - timer->Start;
		if (elapsed >= timer->Period)
		{
			result = 1;
		}
	}
	return result;
}
