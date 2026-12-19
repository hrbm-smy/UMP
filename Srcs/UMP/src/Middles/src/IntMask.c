/** -------------------------------------------------------------------------
 *
 *	@file	IntMask.c
 *	@brief	Masking interrupt
 *	@author	H.Someya
 *	@date	2026/12/19 Pico SDK
 *	@date	2023/05/26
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
#include "IntMask.h"

#include "nullptr.h"

#include "hardware/sync.h"

/* --------------------------------------------------------------------------
 *  P R I V A T E S
 */

/* --------------------------------------------------------------------------
 *  P U B L I C   I N T E R F A C E S
 */

/**
 *  @brief 割り込みマスク @n
 *    実行中のコアで、マスク可能なすべての割り込みをマスクする。
 *  @param priority 割り込みマスクの優先度レベル。本実装では無視する。
 *  @param ctxt コンテキスト。
 *  @return マスク結果。非0:成功。
 */
int IntMask_Mask(
	int32_t priority,
	IntMask *ctxt)
{
	int result = 0;

	(void)priority;

	if (ctxt != nullptr)
	{
		ctxt->Priority = save_and_disable_interrupts();
		result = 1;
	}

	return result;
}

/**
 *  @brief 割り込みマスク復帰 @n
 *    IntMask_Mask() を呼び出したコアで、保存した割り込みマスク状態を復元する。
 *  @param ctxt コンテキスト。
 *  @return なし。
 */
void IntMask_Restore(
	IntMask *ctxt)
{
	if (ctxt != nullptr)
	{
		restore_interrupts(ctxt->Priority);
	}
}
