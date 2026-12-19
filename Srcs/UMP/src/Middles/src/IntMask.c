/** -------------------------------------------------------------------------
 *
 *	@file	IntMask.c
 *	@brief	Masking interrupt
 *	@author	H.Someya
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
#include "Ipl.h"

#include "cmsis_gcc.h"

/* --------------------------------------------------------------------------
 *  P R I V A T E S
 */

/* --------------------------------------------------------------------------
 *  P U B L I C   I N T E R F A C E S
 */

/**
 *  @brief 割り込みマスク @n
 *    指定した優先度以下の割り込みをマスクする。
 *  @param priority マスクする優先度。
 *  @param ctxt コンテキスト。
 *  @return マスク結果。非0:成功。
 */
int IntMask_Mask(
	int32_t priority,
	IntMask *ctxt)
{
	int result = 0;

	if (ctxt != nullptr)
	{
		/*
		 * いろいろ調べたのだが……
		 * BASEPRIを使えば、もっとうまくできそうな気はする。
		 * が、「値が小さいほど優先度が高い」
		 * とはいえ、「0をBASEPRIにセットすると、BASEPRIによるマスクがOFFになる」
		 * などなど、 いろいろ再考すべき点が多い。
		 * Arm® Cortex®-M4 Processor Technical Reference Manual の
		 * 3.9 Exceptions、
		 * また、そこから参照されている、
		 * Arm®v7-M Architecture Reference Manual の
		 * B1.4.3 The special-purpose mask registers
		 * などを参照。
		 */
		// 現状は最大優先度レベルへの対応のみ
		// 要するに全マスクのみ
		if (priority == IplMax())
		{
			ctxt->Priority = __get_PRIMASK();
			__set_PRIMASK(1);
			result = 1;
		}
	}

	return result;
}

/**
 *  @brief 割り込みマスク復帰 @n
 *    マスク前の優先度に戻す。
 *  @param ctxt コンテキスト。
 *  @return なし。
 */
void IntMask_Restore(
	IntMask *ctxt)
{
	if (ctxt != nullptr)
	{
		__set_PRIMASK(ctxt->Priority);
		// http://infocenter.arm.com/help/topic/com.arm.doc.dai0321a/BIHBFEIB.html
		__ISB();
	}
}
