/** -------------------------------------------------------------------------
 *
 *	@file	UmpConfig.c
 *	@brief	USB Mouse Proxy Configuration
 *	@author	H.Someya
 *	@date	2026/10/05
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
#include "UmpConfig.h"

/* --------------------------------------------------------------------------
 *  P R I V A T E S
 */

static const UmpConfig _defaultConfig = {
    .MainButtonAssigns = 0x01,
    .SubButtonAssigns = 0x02,
    .MiddleButtonAssigns = 0x04,
    .X1ButtonAssigns = 0x00,
    .X2ButtonAssigns = 0x10,
    .Fn1ButtonAssigns = 0x20,
    .Fn2ButtonAssigns = 0x40,
    .Fn3ButtonAssigns = 0x80,

    .TrackScrollEnterAssigns = 0x08,
    .TrackScrollExitAssigns = 0xff,
    .TrackScrollThreshold = 20,
    .HSchmittPercentage = 70, // 水平方向には少し入りづらく、
    .VSchmittPercentage = 50, // 垂直方向には少し入りやすい
};

/* --------------------------------------------------------------------------
 *  P U B L I C   I N T E R F A C E S
 */

/**
 *  @brief UMPコンフィグレーション取得 @n
 *    UMPコンフィグレーションを取得する。
 *  @return UMPコンフィグレーション。
 */
const UmpConfig *UmpConfig_Get(void)
{
    return &_defaultConfig;
}
