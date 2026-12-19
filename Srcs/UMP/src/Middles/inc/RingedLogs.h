#ifndef __RingedLogs_H__
#define __RingedLogs_H__

/** -------------------------------------------------------------------------
 *
 *	@file	RingedLogs.h
 *	@brief	Ringed logs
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
#include "RingedFrames.h"

/* --------------------------------------------------------------------------
 *  P U B L I C   D E F I N I T I O N S
 */

/**
 * 蓄積可能数
 */
#define RINGEDLOGS_CAP (128)

/* --------------------------------------------------------------------------
 *  P U B L I C   I N T E R F A C E S
 */

#ifdef __cplusplus
extern "C"
{
#endif

	/**
	 * リングログ アイテム。
	 */
	typedef struct
	{
		/**
		 * Key。
		 */
		uint32_t Key;
		/**
		 * Value。
		 */
		int32_t Value;
	} RingedLogs_Item;

	/**
	 * リングログ コンテキスト。
	 */
	typedef struct
	{
		/**
		 * フレームリングバッファ。
		 */
		RingedFrames Ring;
		/**
		 * フレームリングバッファ用バッファ。
		 */
		int32_t BufferForRing[RF_NEEDED_BUFFER_WORDS(
			RINGEDLOGS_CAP, sizeof(RingedLogs_Item))];
	} RingedLogs;

	/**
	 *  @brief リングログ 初期化 @n
	 *    このモジュールを初期化する。
	 *  @param ctxt コンテキスト。nullの場合デフォルトが使用される。
	 *  @return なし。
	 */
	void RingedLogs_Init(
		RingedLogs *ctxt);

	/**
	 *  @brief リングログ Push @n
	 *    ログを追加する。タイムスタンプは自動で付与される。
	 *  @param key Pushするキー。
	 *  @param value Pushする値。
	 *  @param ctxt コンテキスト。nullの場合デフォルトが使用される。
	 *  @return なし。
	 */
	void RingedLogs_Push(
		uint32_t key, int32_t value,
		RingedLogs *ctxt);

	/**
	 *  @brief リングログ Pop @n
	 *    ログを取得する。
	 *  @param key Popされたキーの格納先。
	 *  @param value Popされた値の格納先。
	 *  @param ts Popされたタイムスタンプの格納先。
	 *  @param ctxt コンテキスト。nullの場合デフォルトが使用される。
	 *  @return あった場合非0。
	 */
	int RingedLogs_Pop(
		uint32_t *key, int32_t *value,
		int64_t *ts,
		RingedLogs *ctxt);

#ifdef __cplusplus
}
#endif

#endif
