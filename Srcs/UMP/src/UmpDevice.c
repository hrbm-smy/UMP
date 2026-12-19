/** -------------------------------------------------------------------------
 *
 *	@file	UmpDevice.c
 *	@brief	USB Mouse Proxy Device
 *	@author	H.Someya
 *	@date	2026/10/04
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
#include "UmpDevice.h"

#include <stddef.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h> // Needed for pio_usb.h

#include "nullptr.h"
#include "Decoders.h"
#include "MinMax.h"
#include "ArrayCap.h"

#include "DebugUart.h"

#include "pio_usb.h"
#include "tusb.h"

/* --------------------------------------------------------------------------
 *  P R I V A T E S
 */

#define UMPDEVICE_DEBUGUART (0)

/**
 * Key作成
 * @param address アドレス
 * @param instance インスタンス
 */
#define UMPDEVICE_KEY(address, instance) \
    ((((instance) << 8) & 0xff00) |      \
     (((address) << 0) & 0xff))

/**
 * インスタンス。
 */
static UmpDevice _instance;

/**
 * @name 動作モード。
 *
 * 動作モード定義。
 *
 * @{
 */

/**
 * トラックスクロールモード。非0とすること。
 */
#define UMPDEVICE_MODE_TRACKSCROLL (1)

/** @}*/

/* --------------------------------------------------------------------------
 *  P U B L I C   I N T E R F A C E S
 */

/**
 *  @brief USBマウスプロキシデバイス インスタンス取得 @n
 *    インスタンスを取得する。
 *  @return インスタンス。
 *    現状、TinyUSBの仕様(コールバックの仕様)から、複数インスタンスは動かせない。
 *    このインスタンスを使用すること。
 */
UmpDevice *UmpDevice_Instance(void)
{
    return &_instance;
}

/**
 *  @brief USBマウスプロキシデバイス 初期化 @n
 *    このモジュールを初期化する。
 *  @param ctxt コンテキスト。
 *    現状、TinyUSBの仕様(コールバックの仕様)から、複数インスタンスは動かせない。
 *    UmpDevice_Instance()を使用すること。
 *  @return なし。
 */
void UmpDevice_Init(
    UmpDevice *ctxt)
{
    if (ctxt != NULL)
    {
        memset(ctxt, 0, sizeof(UmpDevice));

        RingedLogs_Init(&ctxt->RingedLogs);

        Map_Init(
            UMPDEVICE_MICE_CAP, ctxt->MouseMapElms,
            &ctxt->MouseMap);

        // ハードウェアUSBコントローラでHIDマウスデバイス初期化
        tud_init(0);
    }
}

static void UmpDevice_Descriptor(
    const UmpDevice_Drive_In *inputs,
    UmpDevice *ctxt)
{
    // RingedLogs_Push(0x02010101, 0x00000000, &ctxt->RingedLogs);

    // コンフィグを取りやすくしておこうか
    const UmpConfig *config = inputs->Config;

    // レポートディスクリプタをPop
    HidReportDescriptorPacket descPack;
    int32_t descLen = HidReportDescriptorRing_Pop(&descPack, inputs->DescRing);
    if (descLen > 0)
    {
        // Keyを生成し、対応するマウスコンテキストを取得
        int32_t key = UMPDEVICE_KEY(descPack.Address, descPack.Instance);
        UmpMouse *mouse = Map_ValueFor(key, &ctxt->MouseMap);

        // 無い場合には確保して対応づけ
        int32_t count = Map_Count(&ctxt->MouseMap);
        int32_t cap = CAPACITY_OF(ctxt->Mice);
        if ((mouse == nullptr) &&
            (count < cap))
        {
            mouse = &ctxt->Mice[count];
            Map_Relate(mouse, key, &ctxt->MouseMap);
        }

        // 対応づけられた場合は更新
        if (mouse != NULL)
        {
            // マウスコンテキスト全体を初期化
            UmpMouse_Init(mouse);

            // リポートディスクリプタを解析
            HidMouseDescriptorMap_Parse(
                descPack.ReportDesc, descPack.DescLength,
                &mouse->DescMap);

            // スクロール方向シュミットトリガを初期化
            SchmittTrigger_Init(
                0,
                config->HSchmittPercentage, 1,
                config->VSchmittPercentage, 1,
                &mouse->DirectionSchmitt);
        }
    }

    // RingedLogs_Push(0x02010101, 0xffffffff, &ctxt->RingedLogs);
}

static int ShouldEnterTrackScrollMode(
    uint32_t button,
    uint32_t lastButton,
    int32_t currentMode,
    const UmpConfig *config)
{
    (void)config;

    int result = 0;

    uint32_t buttonPressed = button & ~lastButton;
    if ((currentMode == 0) &&
        (buttonPressed & config->TrackScrollEnterAssigns))
    {
        result = 1;
    }

    return result;
}

static int ShouldExitTrackScrollMode(
    uint32_t button,
    uint32_t lastButton,
    int32_t currentMode,
    const UmpConfig *config)
{
    (void)config;

    int result = 0;

    uint32_t buttonPressed = button & ~lastButton;
    if ((currentMode != 0) &&
        (buttonPressed & config->TrackScrollExitAssigns))
    {
        result = 1;
    }

    return result;
}

static uint32_t RemapButtons(
    uint32_t button,
    const UmpConfig *config)
{
    (void)config;

    uint32_t result = 0;

    // 主ボタン
    if (button & config->MainButtonAssigns)
    {
        result |= 0x01;
    }
    // 副ボタン
    if (button & config->SubButtonAssigns)
    {
        result |= 0x02; // 副ボタンに
    }
    // 中ボタン
    if (button & config->MiddleButtonAssigns)
    {
        result |= 0x04; // 中ボタンに
    }
    // X1ボタン
    if (button & config->X1ButtonAssigns)
    {
        result |= 0x08;
    }
    // X2ボタン
    if (button & config->X2ButtonAssigns)
    {
        result |= 0x10;
    }
    // Fn1ボタン
    if (button & config->Fn1ButtonAssigns)
    {
        result |= 0x20;
    }
    // Fn2ボタン
    if (button & config->Fn2ButtonAssigns)
    {
        result |= 0x40;
    }
    // Fn3ボタン
    if (button & config->Fn3ButtonAssigns)
    {
        result |= 0x80;
    }

    return result;
}

static int8_t clamp_i32_to_i8(int32_t v)
{
    if (v > 127)
        return 127;
    if (v < -127)
        return -127;
    return (int8_t)v;
}

static int8_t consume_scroll_steps(
    int32_t *acc, int32_t delta, int32_t threshold)
{
    *acc += delta;

    int16_t steps = 0;
    if (threshold > 0)
    {
        // 割り算とあまり……なんだが、ここはCPU性能にかんがみて
        while (*acc >= threshold)
        {
            *acc -= threshold;
            steps++;
        }
        while (*acc <= -threshold)
        {
            *acc += threshold;
            steps--;
        }
    }

    return clamp_i32_to_i8(steps);
}

static void UmpDevice_ExtendedReport(
    const HidReportPacket *reportPack,
    int32_t packetLen,
    UmpMouse *mouse,
    const UmpDevice_Drive_In *inputs,
    UmpDevice *ctxt)
{
    RingedLogs_Push(0x02020101, 0x00000000, &ctxt->RingedLogs);

    // コンフィグを取りやすくしておこうか
    const UmpConfig *config = inputs->Config;

    // ともあれ履歴にPushしなおす
    RingedFrames_Push(
        reportPack, packetLen,
        0LL, &mouse->ReportHistRing);

    // ボタンデータ取得
    uint32_t button = HidMouseDescriptorMap_Buttons(
        reportPack->Report, reportPack->ReportLength, &mouse->DescMap);

    // ボタンが「押された」「放された」エッジを検知
    uint32_t lastButton = mouse->ButtonState;
    // uint32_t buttonPressed = ctxt->ButtonState | button;
    // uint32_t buttonReleased = ~(ctxt->ButtonState & button);
    mouse->ButtonState = button;

    // トラックスクロールON/OFF判定、モード遷移
    // これは「押下」エッジで遷移
    int32_t lastMode = mouse->Mode;
    if (ShouldEnterTrackScrollMode(button, lastButton, mouse->Mode, config))
    {
        mouse->Mode = UMPDEVICE_MODE_TRACKSCROLL;
    }
    else if (ShouldExitTrackScrollMode(button, lastButton, mouse->Mode, config))
    {
        mouse->Mode = 0;
    }

    if ((mouse->Mode != lastMode) &&
        (mouse->ButtonState != lastButton))
    {
        // モードが変わったときのボタン押下/解放は転送しない
    }
    else
    {
        if (mouse->Mode == UMPDEVICE_MODE_TRACKSCROLL)
        {
            // 縦横どちらにスクロールするか、履歴をたどって傾向を調べる。
            // ジェスチャ認識、的アプローチ。

            // X、Yの累積移動を計算する
            // ここでは、例えば、
            // 「左右にふらふらしながらも上に移動した」なんていう場合、「縦である」
            // という認識にするため、符号付きで累積する。
            int32_t xAcc = 0;
            int32_t yAcc = 0;
            int32_t histCnt = MinS32(
                UMPMOUSE_REPORTHIST_CAP,
                RingedFrames_Count(&mouse->ReportHistRing));
            for (int i = 0; i < histCnt; i++)
            {
                // 最新のリポートを取得
                const HidReportPacket *curr = RingedFrames_ReferWithNew(
                    i, NULL, NULL, &mouse->ReportHistRing);

                int32_t hx = HidMouseDescriptorMap_X(
                    curr->Report, curr->ReportLength, &mouse->DescMap);
                int32_t hy = HidMouseDescriptorMap_Y(
                    curr->Report, curr->ReportLength, &mouse->DescMap);

                xAcc += hx;
                yAcc += hy;
            }

            // ただし、最終的に判断するにおいては、絶対値で判定する。
            // これで、「傾向」になる。
            // ハズ。
            // さらに、シュミットトリガでねばる。
            int32_t denom = abs(xAcc) + abs(yAcc);
            int32_t numer = abs(xAcc);
            int32_t hPercentage = -1;
            if (denom != 0)
            {
                hPercentage = (numer * 100) / denom;
            }
            int dir = SchmittTrigger_State(&mouse->DirectionSchmitt);
            if (hPercentage >= 0)
            {
                dir = SchmittTrigger_Drive(hPercentage, &mouse->DirectionSchmitt);
            }

            // 最終的にレポートをまとめていくよ。
            uint8_t report[5];
            memset(report, 0, sizeof report);

            // ボタンはリマッピング
            report[0] = RemapButtons(button, config);

            // Xは0
            report[1] = 0;
            // Yも0
            report[2] = 0;

            // で、ここでやっとどれだけスクロールするか。
            if (dir == 0)
            {
                // 垂直スクロール(Y方向)
                // 今回のY方向を取得
                int32_t y = HidMouseDescriptorMap_Y(
                    reportPack->Report, reportPack->ReportLength, &mouse->DescMap);

                // 垂直は方向を逆にする
                y = -y;

                // 向きが変わったときのリセットはあったほうがよい気がする、
                // のだが、なんか使用感がしっくりこない。
                // 将来に期待。

                // んで、改めて累積
                int8_t steps = consume_scroll_steps(
                    &mouse->ScrollAcc,
                    y,
                    config->TrackScrollThreshold);

                report[3] = steps;
            }
            else
            {
                // 水平スクロール(X方向)
                // 今回のX方向を取得
                int32_t x = HidMouseDescriptorMap_X(
                    reportPack->Report, reportPack->ReportLength, &mouse->DescMap);

                // 向きが変わったときのリセットはあったほうがよい気がする、
                // のだが、なんか使用感がしっくりこない。
                // 将来に期待。

                // んで、改めて累積
                int8_t steps = consume_scroll_steps(
                    &mouse->ScrollAcc,
                    x,
                    config->TrackScrollThreshold);

                report[4] = steps;
            }

            // で、レポート送信。
            int shouldSend = 0;
            // とはいえ、
            if (lastButton ^ button)
            {
                // ボタン変化あれば送る。
                shouldSend = 1;
            }
            else if (report[3] != 0)
            {
                // 垂直スクロールあれば送る。
                shouldSend = 1;
            }
            else if (report[4] != 0)
            {
                // 水平スクロールあれば送る。
                shouldSend = 1;
            }

            if (shouldSend)
            {
                // なにか送るべき時は送信する。
                tud_hid_report(1, report, sizeof report);
            }
        }
        else
        {
            // 通常モード(ないしはモード不明)時は単に転送
            uint8_t report[5];
            memset(report, 0, sizeof report);

            // とはいえボタンのリマッピングは行う
            report[0] = RemapButtons(button, config);
            report[1] = HidMouseDescriptorMap_X(
                reportPack->Report, reportPack->ReportLength, &mouse->DescMap);
            report[2] = HidMouseDescriptorMap_Y(
                reportPack->Report, reportPack->ReportLength, &mouse->DescMap);
            report[3] = HidMouseDescriptorMap_VWheel(
                reportPack->Report, reportPack->ReportLength, &mouse->DescMap);
            report[4] = HidMouseDescriptorMap_HWheel(
                reportPack->Report, reportPack->ReportLength, &mouse->DescMap);

            tud_hid_report(1, report, sizeof report);
        }
    }

    RingedLogs_Push(0x02020101, 0xffffffff, &ctxt->RingedLogs);
}

static void UmpDevice_Report(
    const UmpDevice_Drive_In *inputs,
    UmpDevice *ctxt)
{
    // レポートをPop
    HidReportPacket reportPack;
    int32_t packetLen = HidReportRing_Pop(&reportPack, inputs->ReportRing);
    if (packetLen > 0)
    {
        // Keyを生成し、対応するマウスマップを取得
        int32_t key = UMPDEVICE_KEY(reportPack.Address, reportPack.Instance);
        UmpMouse *mouse = Map_ValueFor(key, &ctxt->MouseMap);

        if (mouse == NULL)
        {
            // 対応づけられない場合はデフォルト動作
            // ボタンとマウスカーソルポインタのX、Yだけ
            uint8_t report[5];
            memset(report, 0, sizeof report);
            report[0] = Decoders_Defaulted8At(
                0, reportPack.Report, reportPack.ReportLength, 0);
            report[1] = Decoders_Defaulted8At(
                1, reportPack.Report, reportPack.ReportLength, 0);
            report[2] = Decoders_Defaulted8At(
                2, reportPack.Report, reportPack.ReportLength, 0);

            // レポート送信
            tud_hid_report(1, report, sizeof report);
        }
        else
        {
            // 対応づけられた場合、いろいろ工夫が始まる
            UmpDevice_ExtendedReport(
                &reportPack, packetLen,
                mouse,
                inputs, ctxt);
        }
    }
}

static void UmpDevice_ReportLogs(RingedLogs *logs)
{
#if (UMPDEVICE_DEBUGUART != 0)
    if (DEBUGUART_HASCOMPLETED())
    {
        uint32_t key = 0;
        int32_t value = 0;
        int64_t ts = 0;
        int poped = RingedLogs_Pop(&key, &value, &ts, logs);
        if (poped != 0)
        {
            char msg[64];
            snprintf(
                msg, sizeof(msg),
                "%08" PRIx32 ",%08" PRIx32 ",%" PRIu32 "\r\n",
                key, (uint32_t)value, (uint32_t)ts);
            DEBUGUART_BEGIN(msg);
        }
    }
#endif
}

/**
 *  @brief USBマウスプロキシデバイス 駆動 @n
 *    このモジュールを駆動する。
 *  @param inputs このモジュールへの入力。
 *  @param ctxt コンテキスト。
 *    現状、TinyUSBの仕様(コールバックの仕様)から、複数インスタンスは動かせない。
 *    UmpDevice_Instance()を使用すること。
 *  @return なし。
 */
void UmpDevice_Drive(
    const UmpDevice_Drive_In *inputs,
    UmpDevice *ctxt)
{
    if ((ctxt != NULL) &&
        (inputs != NULL))
    {
        tud_task();

        if (tud_hid_ready())
        {
            // レポートディスクリプタの処理
            UmpDevice_Descriptor(inputs, ctxt);

            // レポートの処理
            UmpDevice_Report(inputs, ctxt);
        }

        UmpDevice_ReportLogs(&ctxt->RingedLogs);
    }
}
