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
#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "lvgl.h"

typedef enum {
    ITEM_COIN = 0,
    ITEM_GOURD,
    ITEM_PEACH,
    ITEM_POMEGRANATE,
    ITEM_NECKLACE,
    ITEM_KNOT,
    ITEM_JADE,
    ITEM_BRUSH,
    ITEM_GUQIN,
    ITEM_XIAO,
    ITEM_DIZI,
    ITEM_SACHET,
    ITEM_RABBIT_LANTERN,
    ITEM_INGOT,
    ITEM_RUYI,
    ITEM_KOI,
    ITEM_SKY_LANTERN,
    ITEM_COUNT,
} item_type_t;

typedef enum {
    RARITY_COMMON = 0,
    RARITY_RARE,
    RARITY_HIDDEN,
} catalog_rarity_t;

typedef struct {
    item_type_t type;
    const char *name;
    const char *subtitle;
    const lv_img_dsc_t *img;
    bool hidden;
    bool wish_item;
    catalog_rarity_t rarity;
    uint16_t score;
} catalog_item_t;

#define CATALOG_NORMAL_COUNT 15
#define CATALOG_HIDDEN_COUNT 2
#define CATALOG_COUNT        (CATALOG_NORMAL_COUNT + CATALOG_HIDDEN_COUNT)
#define ROUND_TYPE_COUNT     3
#define COPIES_PER_TYPE      2
#define ROUND_ITEM_COUNT     (ROUND_TYPE_COUNT * COPIES_PER_TYPE)
#define TRAY_CAPACITY        ROUND_ITEM_COUNT

extern const catalog_item_t g_game_catalog[CATALOG_COUNT];

const catalog_item_t *game_catalog_get(item_type_t type);
void game_catalog_pick_round(item_type_t out_types[ROUND_TYPE_COUNT]);
