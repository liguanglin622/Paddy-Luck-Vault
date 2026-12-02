/*
 * 谷仓共创计划 · 谷仓 SDGOODS 开放平台基础工程
 * 应用层示例
 * https://github.com/SDGOODS/SDGOODS-ESP32S3
 *
 * Copyright (c) 2026 深圳希德创新网络有限公司 (SDGOODS)
 * 「谷仓共创计划」与「谷仓 SDGOODS 开放平台」项目、谷仓次元屏（谷仓电子徽章）设备，
 *   以及本基础代码的著作权与相关权利，均归深圳希德创新网络有限公司所有。
 * SPDX-License-Identifier: Apache-2.0
 *
 * 本文件属于应用层，以 Apache-2.0 发布：可自由商用、可闭源分发，
 * 只需保留本声明并携带 NOTICE 文件。详见 LICENSING.md。
 */

/*
 * 谷仓共创计划 · 接福纳财
 * 图鉴与每轮掉落组合
 * SPDX-License-Identifier: Apache-2.0
 */
#include "game_catalog.h"

#include <string.h>
#include "esp_random.h"
#include "game_assets.h"

const catalog_item_t g_game_catalog[CATALOG_COUNT] = {
    { ITEM_COIN,           "铜钱",     "招财纳福", &img_item_coin,           false, false, RARITY_COMMON, 100 },
    { ITEM_GOURD,          "葫芦",     "福禄绵长", &img_item_gourd,          false, false, RARITY_COMMON, 100 },
    { ITEM_PEACH,          "寿桃",     "福寿安康", &img_item_peach,          false, false, RARITY_COMMON, 100 },
    { ITEM_POMEGRANATE,    "石榴",     "多子多福", &img_item_pomegranate,    false, false, RARITY_COMMON, 100 },
    { ITEM_NECKLACE,       "璎珞",     "华彩盈身", &img_item_necklace,       false, false, RARITY_RARE,   160 },
    { ITEM_KNOT,           "中国结",   "结缘纳吉", &img_item_knot,           false, false, RARITY_RARE,   120 },
    { ITEM_JADE,           "玉佩",     "温润如意", &img_item_jade,           false, false, RARITY_RARE,   140 },
    { ITEM_BRUSH,          "毛笔",     "落笔生花", &img_item_brush,          false, false, RARITY_COMMON, 100 },
    { ITEM_GUQIN,          "古琴",     "清音雅韵", &img_item_guqin,          false, false, RARITY_RARE,   160 },
    { ITEM_XIAO,           "箫",       "月下清音", &img_item_xiao,           false, false, RARITY_COMMON, 120 },
    { ITEM_DIZI,           "笛",       "春风一曲", &img_item_dizi,           false, false, RARITY_COMMON, 120 },
    { ITEM_SACHET,         "香囊",     "暗香盈袖", &img_item_sachet,         false, false, RARITY_COMMON, 120 },
    { ITEM_RABBIT_LANTERN, "兔子花灯", "月兔呈祥", &img_item_rabbit_lantern, false, false, RARITY_RARE,   180 },
    { ITEM_INGOT,          "金元宝",   "财源广进", &img_item_ingot,          false, false, RARITY_COMMON, 160 },
    { ITEM_RUYI,           "玉如意",   "万事顺遂", &img_item_ruyi,           false, false, RARITY_RARE,   180 },
    { ITEM_KOI,            "锦鲤",     "好运莲莲", &img_item_koi,            true,  true,  RARITY_HIDDEN, 300 },
    { ITEM_SKY_LANTERN,    "孔明灯",   "心愿上达", &img_item_sky_lantern,    true,  true,  RARITY_HIDDEN, 300 },
};

const catalog_item_t *game_catalog_get(item_type_t type)
{
    if (type < 0 || type >= ITEM_COUNT) {
        return NULL;
    }
    return &g_game_catalog[type];
}

void game_catalog_pick_round(item_type_t out_types[ROUND_TYPE_COUNT])
{
    int pool[CATALOG_NORMAL_COUNT];
    for (int i = 0; i < CATALOG_NORMAL_COUNT; ++i) {
        pool[i] = i;
    }
    for (int i = CATALOG_NORMAL_COUNT - 1; i > 0; --i) {
        int j = (int)(esp_random() % (uint32_t)(i + 1));
        int tmp = pool[i];
        pool[i] = pool[j];
        pool[j] = tmp;
    }
    out_types[0] = (item_type_t)pool[0];
    out_types[1] = (item_type_t)pool[1];
    out_types[2] = (item_type_t)(CATALOG_NORMAL_COUNT + (esp_random() & 1u));

    for (int i = ROUND_TYPE_COUNT - 1; i > 0; --i) {
        int j = (int)(esp_random() % (uint32_t)(i + 1));
        item_type_t tmp = out_types[i];
        out_types[i] = out_types[j];
        out_types[j] = tmp;
    }
}
