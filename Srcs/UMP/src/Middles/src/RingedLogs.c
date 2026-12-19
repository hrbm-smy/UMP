/** -------------------------------------------------------------------------
 *
 *	@file	RingedLogs.c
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
#include "RingedLogs.h"

#include "nullptr.h"
#include "IntMask.h"
#include "Ipl.h"
#include "Stopwatch.h"

/* --------------------------------------------------------------------------
 *  P R I V A T E S
 */

static RingedLogs m_rlDefault;

/* --------------------------------------------------------------------------
 *  P U B L I C   I N T E R F A C E S
 */

/**
 *  @brief リングログ 初期化 @n
 *    このモジュールを初期化する。
 *  @param ctxt コンテキスト。nullの場合デフォルトが使用される。
 *  @return なし。
 */
void RingedLogs_Init(
	RingedLogs *ctxt)
{
	// コンテキストnullの場合はデフォルトコンテキストに置き換え
	if (ctxt == nullptr)
	{
		ctxt = &m_rlDefault;
	}

	IntMask im;
	if (IntMask_Mask(IplMax(), &im))
	{
		// 当面、サイズが大きいことがあるので、
		// リングバッファの初期化だけにしておく
		RingedFrames_Init(
			RINGEDLOGS_CAP, sizeof(RingedLogs_Item),
			ctxt->BufferForRing, &ctxt->Ring);

		IntMask_Restore(&im);
	}
}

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
	RingedLogs *ctxt)
{
	// コンテキストnullの場合はデフォルトコンテキストに置き換え
	if (ctxt == nullptr)
	{
		ctxt = &m_rlDefault;
	}

	// タイムスタンプをスナップショット
	int64_t ts = Stopwatch_Counter();

	// Pushデータを作成
	RingedLogs_Item item;
	item.Key = key;
	item.Value = value;

	// 割り込み禁止してPush
	IntMask im;
	if (IntMask_Mask(IplMax(), &im))
	{
		RingedFrames_Push(&item, sizeof(item), ts, &ctxt->Ring);

		IntMask_Restore(&im);
	}
}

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
	RingedLogs *ctxt)
{
	int result = 0;

	// 結果を初期化
	if (key != nullptr)
	{
		*key = 0;
	}
	if (value != nullptr)
	{
		*value = 0;
	}
	if (ts != nullptr)
	{
		*ts = 0;
	}

	// コンテキストnullの場合はデフォルトコンテキストに置き換え
	if (ctxt == nullptr)
	{
		ctxt = &m_rlDefault;
	}

	RingedLogs_Item item;
	int64_t popTs;
	// 割り込み禁止してPop
	int32_t popSz = 0;
	IntMask im;
	if (IntMask_Mask(IplMax(), &im))
	{
		popSz = RingedFrames_Pop(&item, sizeof(item), &popTs, &ctxt->Ring);

		IntMask_Restore(&im);
	}

	// 結果を反映
	if (popSz > 0)
	{
		if (key != nullptr)
		{
			*key = item.Key;
		}
		if (value != nullptr)
		{
			*value = item.Value;
		}
		if (ts != nullptr)
		{
			*ts = popTs;
		}
		result = 1;
	}

	return result;
}
