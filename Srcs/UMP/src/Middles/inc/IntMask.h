#ifndef __IntMask_H__
#define __IntMask_H__

/** -------------------------------------------------------------------------
 *
 *	@file	IntMask.h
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
	 * 割り込みマスク コンテキスト
	 */
	typedef struct
	{
		/**
		 * IntMask_Mask() 呼び出し前の割り込みマスク状態。
		 */
		uint32_t Priority;
	} IntMask;

	/**
	 *  @brief 割り込みマスク @n
	 *    実行中のコアで、指定した優先度レベルに応じて割り込みをマスクする。
	 *  @param priority 割り込みマスクの優先度レベル。
	 *  @param ctxt コンテキスト。
	 *  @return マスク結果。非0:成功。
	 */
	int IntMask_Mask(
		int32_t priority,
		IntMask *ctxt);

	/**
	 *  @brief 割り込みマスク復帰 @n
	 *    IntMask_Mask() を呼び出したコアで、保存した割り込みマスク状態を復元する。
	 *  @param ctxt コンテキスト。
	 *  @return なし。
	 */
	void IntMask_Restore(
		IntMask *ctxt);

#ifdef __cplusplus
}
#endif

#endif
