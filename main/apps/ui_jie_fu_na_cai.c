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
 * 接福纳财 —— 按参考稿重排的六屏国风接物小游戏
 *
 * 六屏：首页 / 游戏 / 暂停 / 结算 / 图鉴 / 成就许愿
 * 规则：每轮随机 2 个常规图鉴物 + 锦鲤或孔明灯，共 3 类、每类 2 件；
 *       接满 6 件成功。漏接 0/3，到 3 次结束；乌云落雷立即失败。
 */

#include "ui_jie_fu_na_cai.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "esp_log.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "lvgl.h"

#include "sdgoods_board.h"
#include "sdgoods_cc.h"
#include "game_assets.h"
#include "game_catalog.h"

LV_FONT_DECLARE(cn_font_12);
LV_FONT_DECLARE(cn_font_14);
LV_FONT_DECLARE(cn_font_16);
LV_FONT_DECLARE(si_yuan_black_fn_12);

static const char *TAG = "jie_fu_na_cai";

#define SCREEN_W            360
#define SCREEN_H            360
#define FRAME_MS            33
#define ROUND_MS            60000
#define MAX_MISSES          3
#define MAX_DROPS           10
#define DROP_ITEM_SIZE      40
#define DROP_CLOUD_W        64
#define DROP_CLOUD_H        42
#define TRAY_GROUP_W        180
#define TRAY_GROUP_H        165
#define TRAY_CATCH_Y        244
#define TRAY_CATCH_HALF_W   62
#define PAGE_COUNT          8

#define COL_INK             lv_color_hex(0x304A43)
#define COL_DEEP            lv_color_hex(0x2F5C56)
#define COL_TEAL            lv_color_hex(0x6E9B90)
#define COL_GOLD            lv_color_hex(0xD7A84B)
#define COL_GOLD_L          lv_color_hex(0xF4D98C)
#define COL_CREAM           lv_color_hex(0xFFF8E8)
#define COL_RED             lv_color_hex(0xB84338)
#define COL_RED_L           lv_color_hex(0xD97867)
#define COL_PINK            lv_color_hex(0xEFB0AA)
#define COL_PALE            lv_color_hex(0xE8EFE4)
#define COL_DARK            lv_color_hex(0x173E48)

#define NVS_NS              "jfnc"
#define KEY_COINS           "coins"
#define KEY_WINS            "wins"
#define KEY_BEST            "best"
#define KEY_SEEN            "seen"
#define KEY_KOI             "koi"
#define KEY_LANTERN         "lantern"
#define KEY_SAFE            "safe"
#define KEY_SEED            "seed"

typedef enum {
    PAGE_HOME = 0,
    PAGE_PLAY,
    PAGE_LIBRARY,
    PAGE_ACHIEVE,
    PAGE_RESULT,
    PAGE_WISH_CHOICE,
    PAGE_WISH_ANIM,
    PAGE_HELP,
} page_t;

typedef enum {
    ROUND_IDLE = 0,
    ROUND_PLAYING,
    ROUND_PAUSED,
    ROUND_LIGHTNING,
    ROUND_SUCCESS,
    ROUND_FAIL,
} round_state_t;

typedef enum {
    FAIL_NONE = 0,
    FAIL_MISSES,
    FAIL_TIME,
    FAIL_TRAY_FULL,
    FAIL_LIGHTNING,
} fail_reason_t;

typedef enum {
    WISH_DOUBLE = 0,
    WISH_SCORE,
    WISH_REPLAY,
} wish_type_t;

typedef enum {
    FILTER_ALL = 0,
    FILTER_COMMON,
    FILTER_RARE,
    FILTER_HIDDEN,
} lib_filter_t;

typedef struct {
    bool active;
    bool cloud;
    item_type_t type;
    lv_obj_t *img;
    float base_x;
    float x;
    float y;
    float vy;
    float sway;
    float phase;
    int size;
} drop_t;

typedef struct {
    lv_obj_t *scr;
    lv_obj_t *bg;
    lv_obj_t *pages[PAGE_COUNT];

    lv_obj_t *home_group;
    lv_obj_t *home_coins;
    lv_obj_t *home_toast;
    int64_t home_toast_until;

    lv_obj_t *game_page;
    lv_obj_t *tray_group;
    lv_obj_t *tray_hero;
    lv_obj_t *tray_img;
    lv_obj_t *tray_slots[TRAY_CAPACITY];
    lv_obj_t *drop_layer;
    lv_obj_t *hud_time;
    lv_obj_t *hud_score;
    lv_obj_t *hud_misses;
    lv_obj_t *hud_effect;
    lv_obj_t *toast;
    int64_t toast_until_ms;
    lv_obj_t *pause_overlay;
    lv_obj_t *lightning_overlay;
    int64_t lightning_until_ms;

    lib_filter_t lib_filter;
    lv_obj_t *lib_tab[4];
    lv_obj_t *lib_progress;
    lv_obj_t *lib_bar;
    lv_obj_t *lib_card[CATALOG_COUNT];
    lv_obj_t *lib_icon[CATALOG_COUNT];
    lv_obj_t *lib_name[CATALOG_COUNT];
    lv_obj_t *lib_badge[CATALOG_COUNT];

    lv_obj_t *ach_cards[6];
    lv_obj_t *ach_states[6];
    lv_obj_t *ach_summary;

    lv_obj_t *result_banner_ok;
    lv_obj_t *result_banner_fail;
    lv_obj_t *result_state;
    lv_obj_t *result_collect;
    lv_obj_t *result_time;
    lv_obj_t *result_combo;
    lv_obj_t *result_score;
    lv_obj_t *result_record;
    lv_obj_t *result_coin_reward;
    lv_obj_t *result_flower_reward;
    lv_obj_t *result_scroll_reward;
    lv_obj_t *result_fail_reason;
    lv_obj_t *result_wish_btn;
    lv_obj_t *result_home_btn;

    lv_obj_t *wish_cards[3];
    lv_obj_t *wish_check[3];
    lv_obj_t *wish_choice_medal;

    lv_obj_t *wish_bg;
    lv_obj_t *wish_title;
    lv_obj_t *wish_hero;
    lv_obj_t *wish_lantern[3];
    lv_obj_t *wish_koi;
    lv_obj_t *wish_ripple[3];
    lv_obj_t *wish_status;
    lv_obj_t *wish_done_btn;

    drop_t drops[MAX_DROPS];
    int drop_used;
    item_type_t round_types[ROUND_TYPE_COUNT];
    item_type_t round_hidden_type;
    item_type_t round_plan[ROUND_ITEM_COUNT];
    int round_plan_idx;
    int collected;
    int missed;
    int combo;
    int max_combo;
    int round_coins;
    int64_t round_elapsed_ms;
    int64_t next_spawn_ms;
    int64_t next_cloud_ms;
    bool cloud_hit;
    bool paused_by_shell;
    fail_reason_t fail_reason;
    round_state_t round_state;
    float tray_x;
    page_t page;
    wish_type_t selected_wish;

    uint32_t total_coins;
    uint32_t wins;
    uint32_t best_collected;
    uint32_t seen_mask;
    uint8_t koi_wish;
    uint8_t lantern_wish;
    uint8_t safe_rounds;
    uint8_t pending_coin_x2;
    uint8_t pending_score_pct;
    uint8_t next_round_coin_x2;
    uint8_t next_round_score_pct;
    uint8_t free_replays;
    bool checkin_claimed;
    bool last_new_record;

    int64_t last_frame_us;
    int64_t anim_ms;
    bool wish_animating;
    bool initialized;
} app_t;

static app_t s_app;
static sdgoods_tap_ctx_t s_tap_ctx[34];
static int s_tap_ctx_used;

static void stats_save(void);
static void show_page(page_t page);
static void start_round(void);
static void finish_round(bool success, fail_reason_t reason);
static void update_result(bool success, fail_reason_t reason);
static void update_home(void);
static void update_library(void);
static void update_achievements(void);
static void wish_select(wish_type_t wish);
static void enter_wish_animation(void);
static void apply_wish(wish_type_t wish);
static void trigger_lightning(void);

static void bind_tap(lv_obj_t *obj, void (*cb)(void *), void *ud)
{
    if (!obj || !cb) return;
    if (s_tap_ctx_used >= (int)(sizeof(s_tap_ctx) / sizeof(s_tap_ctx[0]))) {
        ESP_LOGW(TAG, "tap context pool exhausted");
        return;
    }
    sdgoods_tap_bind(obj, &s_tap_ctx[s_tap_ctx_used++], cb, ud);
}

static lv_obj_t *make_label(lv_obj_t *parent, const char *text, const lv_font_t *font,
                            lv_color_t color, int x, int y)
{
    lv_obj_t *label = lv_label_create(parent);
    lv_label_set_text(label, text ? text : "");
    lv_obj_set_style_text_font(label, font, 0);
    lv_obj_set_style_text_color(label, color, 0);
    lv_obj_set_pos(label, x, y);
    lv_obj_clear_flag(label, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    return label;
}

static lv_obj_t *make_center_label(lv_obj_t *parent, const char *text, const lv_font_t *font,
                                   lv_color_t color, int y)
{
    lv_obj_t *label = make_label(parent, text, font, color, 0, y);
    lv_obj_set_width(label, SCREEN_W);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
    return label;
}

static lv_obj_t *make_center_label_in(lv_obj_t *parent, const char *text,
                                      const lv_font_t *font, lv_color_t color, int y)
{
    if (parent) lv_obj_update_layout(parent);
    int w = parent ? lv_obj_get_content_width(parent) : SCREEN_W;
    lv_obj_t *label = make_label(parent, text, font, color, 0, y);
    lv_obj_set_width(label, w);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
    return label;
}

static lv_obj_t *make_panel(lv_obj_t *parent, int x, int y, int w, int h, lv_color_t bg)
{
    lv_obj_t *panel = lv_obj_create(parent);
    lv_obj_set_pos(panel, x, y);
    lv_obj_set_size(panel, w, h);
    lv_obj_set_style_bg_color(panel, bg, 0);
    lv_obj_set_style_bg_grad_color(panel, lv_color_hex(0xF6E8C9), 0);
    lv_obj_set_style_bg_grad_dir(panel, LV_GRAD_DIR_VER, 0);
    lv_obj_set_style_bg_opa(panel, LV_OPA_90, 0);
    lv_obj_set_style_radius(panel, 15, 0);
    lv_obj_set_style_border_width(panel, 2, 0);
    lv_obj_set_style_border_color(panel, COL_GOLD, 0);
    lv_obj_set_style_shadow_width(panel, 6, 0);
    lv_obj_set_style_shadow_color(panel, COL_DEEP, 0);
    lv_obj_set_style_shadow_opa(panel, LV_OPA_20, 0);
    lv_obj_set_style_pad_all(panel, 0, 0);
    lv_obj_clear_flag(panel, LV_OBJ_FLAG_SCROLLABLE);
    return panel;
}

static lv_obj_t *make_button(lv_obj_t *parent, const char *text, int x, int y, int w, int h,
                             bool primary, void (*cb)(void *), void *ud)
{
    lv_obj_t *btn = lv_btn_create(parent);
    lv_obj_set_pos(btn, x, y);
    lv_obj_set_size(btn, w, h);
    lv_obj_set_style_radius(btn, h / 2, 0);
    lv_obj_set_style_border_width(btn, 1, 0);
    lv_obj_set_style_border_color(btn, primary ? COL_GOLD_L : COL_GOLD, 0);
    lv_obj_set_style_shadow_width(btn, primary ? 6 : 2, 0);
    lv_obj_set_style_shadow_color(btn, COL_DEEP, 0);
    lv_obj_set_style_shadow_opa(btn, LV_OPA_20, 0);
    if (primary) {
        lv_obj_set_style_bg_color(btn, COL_CREAM, 0);
        lv_obj_set_style_bg_grad_color(btn, COL_GOLD_L, 0);
        lv_obj_set_style_bg_grad_dir(btn, LV_GRAD_DIR_VER, 0);
        lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
    } else {
        lv_obj_set_style_bg_color(btn, COL_CREAM, 0);
        lv_obj_set_style_bg_opa(btn, LV_OPA_90, 0);
    }
    lv_obj_t *label = lv_label_create(btn);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_font(label, &cn_font_14, 0);
    lv_obj_set_style_text_color(label, COL_DEEP, 0);
    lv_obj_center(label);
    bind_tap(btn, cb, ud);
    return btn;
}

static lv_obj_t *make_image(lv_obj_t *parent, const lv_img_dsc_t *src, int x, int y, int zoom);

static lv_obj_t *make_wide_icon_button(lv_obj_t *parent, const lv_img_dsc_t *icon,
                                       const char *text, int x, int y, int w, int h,
                                       void (*cb)(void *), void *ud)
{
    lv_obj_t *btn = make_button(parent, text, x, y, w, h, false, cb, ud);
    lv_obj_t *icon_img = make_image(btn, icon, 11, (h - 22) / 2, 115);
    lv_obj_t *lbl = lv_obj_get_child(btn, 0);
    if (lbl) lv_obj_align(lbl, LV_ALIGN_CENTER, 10, 0);
    return btn;
}

static lv_obj_t *make_image(lv_obj_t *parent, const lv_img_dsc_t *src, int x, int y, int zoom)
{
    lv_obj_t *img = lv_img_create(parent);
    lv_img_set_src(img, src);
    lv_obj_set_pos(img, x, y);
    if (zoom != 256) {
        /* lv_img_set_zoom() keeps the object box at the source size and scales
         * the pixels around the center.  Compensate so (x,y) remains the
         * visual top-left corner of the scaled artwork. */
        lv_obj_update_layout(img);
        lv_coord_t ow = lv_obj_get_width(img);
        lv_coord_t oh = lv_obj_get_height(img);
        lv_img_set_zoom(img, (uint16_t)zoom);
        int dw = (ow * zoom) / 256;
        int dh = (oh * zoom) / 256;
        lv_obj_set_pos(img, x - (ow - dw) / 2, y - (oh - dh) / 2);
    }
    lv_obj_clear_flag(img, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    return img;
}

static lv_obj_t *make_icon_button(lv_obj_t *parent, const lv_img_dsc_t *icon,
                                  int x, int y, int size, int zoom,
                                  void (*cb)(void *), void *ud)
{
    lv_obj_t *btn = lv_btn_create(parent);
    lv_obj_set_pos(btn, x, y);
    lv_obj_set_size(btn, size, size);
    lv_obj_set_style_bg_opa(btn, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(btn, 0, 0);
    lv_obj_set_style_shadow_width(btn, 0, 0);
    lv_obj_set_style_pad_all(btn, 0, 0);
    lv_obj_t *img = make_image(btn, icon, 0, 0, zoom);
    lv_obj_center(img);
    bind_tap(btn, cb, ud);
    return btn;
}

static lv_obj_t *make_nav_button(lv_obj_t *parent, const lv_img_dsc_t *icon, const char *text,
                                 int x, int y, int w, void (*cb)(void *), void *ud)
{
    lv_obj_t *btn = lv_btn_create(parent);
    lv_obj_set_pos(btn, x, y);
    lv_obj_set_size(btn, w, 50);
    lv_obj_set_style_bg_opa(btn, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(btn, 0, 0);
    lv_obj_set_style_shadow_width(btn, 0, 0);
    lv_obj_set_style_pad_all(btn, 0, 0);
    make_image(btn, icon, (w - 22) / 2, 0, 117);
    lv_obj_t *lbl = make_label(btn, text, &cn_font_12, COL_DEEP, (w - 52) / 2, 27);
    lv_obj_set_width(lbl, 52);
    lv_label_set_long_mode(lbl, LV_LABEL_LONG_CLIP);
    lv_obj_set_style_text_align(lbl, LV_TEXT_ALIGN_CENTER, 0);
    bind_tap(btn, cb, ud);
    return btn;
}

static lv_obj_t *make_page(void)
{
    lv_obj_t *page = lv_obj_create(s_app.scr);
    lv_obj_set_pos(page, 0, 0);
    lv_obj_set_size(page, SCREEN_W, SCREEN_H);
    lv_obj_set_style_bg_opa(page, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(page, 0, 0);
    lv_obj_set_style_pad_all(page, 0, 0);
    lv_obj_clear_flag(page, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    return page;
}

static void stats_load(void)
{
    /* Mirrors the reference home HUD on a fresh install. */
    s_app.total_coins = 25888;
    nvs_handle_t h;
    if (nvs_open(NVS_NS, NVS_READWRITE, &h) != ESP_OK) return;
    nvs_get_u32(h, KEY_COINS, &s_app.total_coins);
    nvs_get_u32(h, KEY_WINS, &s_app.wins);
    nvs_get_u32(h, KEY_BEST, &s_app.best_collected);
    nvs_get_u32(h, KEY_SEEN, &s_app.seen_mask);
    nvs_get_u8(h, KEY_KOI, &s_app.koi_wish);
    nvs_get_u8(h, KEY_LANTERN, &s_app.lantern_wish);
    nvs_get_u8(h, KEY_SAFE, &s_app.safe_rounds);
    uint8_t seeded = 0;
    nvs_get_u8(h, KEY_SEED, &seeded);
    if (!seeded) {
        s_app.total_coins = 25888;
        nvs_set_u32(h, KEY_COINS, s_app.total_coins);
        nvs_set_u8(h, KEY_SEED, 1);
        nvs_commit(h);
    } else if (s_app.total_coins == 0) {
        s_app.total_coins = 25888;
    }
    nvs_close(h);
}

static void stats_save(void)
{
    sdgoods_touch_flash_window(320);
    nvs_handle_t h;
    if (nvs_open(NVS_NS, NVS_READWRITE, &h) == ESP_OK) {
        nvs_set_u32(h, KEY_COINS, s_app.total_coins);
        nvs_set_u32(h, KEY_WINS, s_app.wins);
        nvs_set_u32(h, KEY_BEST, s_app.best_collected);
        nvs_set_u32(h, KEY_SEEN, s_app.seen_mask);
        nvs_set_u8(h, KEY_KOI, s_app.koi_wish);
        nvs_set_u8(h, KEY_LANTERN, s_app.lantern_wish);
        nvs_set_u8(h, KEY_SAFE, s_app.safe_rounds);
        nvs_commit(h);
        nvs_close(h);
    }
    sdgoods_touch_flash_window_end();
}

static bool is_seen(item_type_t type)
{
    return (s_app.seen_mask & (1u << (int)type)) != 0;
}

static void mark_seen(item_type_t type)
{
    s_app.seen_mask |= (1u << (int)type);
}

static const char *wish_name(wish_type_t wish)
{
    switch (wish) {
        case WISH_DOUBLE: return "双倍元宝";
        case WISH_SCORE:  return "增加分数 +50%";
        case WISH_REPLAY: return "再玩 2 次";
    }
    return "";
}

static const char *fail_text(fail_reason_t reason)
{
    switch (reason) {
        case FAIL_MISSES:    return "漏接 3 件，福气溜走了";
        case FAIL_TIME:      return "时间到，还有福物未入盘";
        case FAIL_TRAY_FULL: return "托盘已满，再也接不下啦";
        case FAIL_LIGHTNING: return "乌云落雷，托盘被击中";
        default:             return "再接一次，福气就在下一盘";
    }
}

static void show_toast(const char *text, int duration_ms)
{
    if (!s_app.toast) return;
    lv_label_set_text(s_app.toast, text);
    lv_obj_clear_flag(s_app.toast, LV_OBJ_FLAG_HIDDEN);
    s_app.toast_until_ms = esp_timer_get_time() / 1000 + duration_ms;
}

static void clear_drops(void)
{
    for (int i = 0; i < MAX_DROPS; ++i) {
        if (s_app.drops[i].img) {
            lv_obj_del(s_app.drops[i].img);
            s_app.drops[i].img = NULL;
        }
        s_app.drops[i].active = false;
    }
    s_app.drop_used = 0;
    for (int i = 0; i < TRAY_CAPACITY; ++i) {
        if (s_app.tray_slots[i]) {
            lv_obj_add_flag(s_app.tray_slots[i], LV_OBJ_FLAG_HIDDEN);
            lv_img_set_src(s_app.tray_slots[i], NULL);
        }
    }
}

static void update_hud(void)
{
    if (!s_app.hud_time) return;
    int sec = (int)((ROUND_MS - s_app.round_elapsed_ms + 999) / 1000);
    if (sec < 0) sec = 0;
    char buf[64];
    snprintf(buf, sizeof(buf), "00:%02d", sec);
    lv_label_set_text(s_app.hud_time, buf);
    snprintf(buf, sizeof(buf), "%d/%d", s_app.missed, MAX_MISSES);
    lv_label_set_text(s_app.hud_misses, buf);
    lv_obj_set_style_text_color(s_app.hud_misses,
        s_app.missed >= MAX_MISSES - 1 ? COL_RED : COL_DEEP, 0);
    snprintf(buf, sizeof(buf), "%lu", (unsigned long)(s_app.total_coins + (uint32_t)s_app.round_coins));
    lv_label_set_text(s_app.hud_score, buf);
}

static void set_wish_effect_text(void)
{
    if (!s_app.hud_effect) return;
    if (s_app.next_round_coin_x2) lv_label_set_text(s_app.hud_effect, "福愿生效 · 元宝 x2");
    else if (s_app.next_round_score_pct) lv_label_set_text(s_app.hud_effect, "福愿生效 · 分数 +50%");
    else if (s_app.free_replays) lv_label_set_text(s_app.hud_effect, "福愿余韵 · 再玩 2 次");
    else lv_label_set_text(s_app.hud_effect, "");
}

static void spawn_drop(item_type_t type, bool cloud)
{
    if (s_app.drop_used >= MAX_DROPS) return;
    int idx = -1;
    for (int i = 0; i < MAX_DROPS; ++i) {
        if (!s_app.drops[i].active) { idx = i; break; }
    }
    if (idx < 0) return;

    drop_t *d = &s_app.drops[idx];
    memset(d, 0, sizeof(*d));
    d->active = true;
    d->cloud = cloud;
    d->type = type;
    d->size = cloud ? DROP_CLOUD_H : DROP_ITEM_SIZE;
    float half_w = cloud ? DROP_CLOUD_W * 0.5f : DROP_ITEM_SIZE * 0.5f;
    float min_x = 8.0f + half_w;
    float max_x = (float)SCREEN_W - 8.0f - half_w;
    d->base_x = min_x + (float)(esp_random() % (uint32_t)(max_x - min_x));
    d->x = d->base_x;
    d->y = -35.0f;
    d->vy = cloud ? (1.25f + (float)(esp_random() % 35u) / 100.0f)
                  : (1.45f + (float)(esp_random() % 65u) / 100.0f);
    d->sway = cloud ? 12.0f : 5.0f;
    d->phase = (float)(esp_random() % 628u) / 100.0f;
    d->img = make_image(s_app.drop_layer, cloud ? &img_obstacle_cloud : game_catalog_get(type)->img,
                        (int)d->x, (int)d->y, cloud ? 186 : 183);
    s_app.drop_used++;
}

static void spawn_next_collectible(void)
{
    if (s_app.round_plan_idx >= ROUND_ITEM_COUNT) return;
    spawn_drop(s_app.round_plan[s_app.round_plan_idx++], false);
}

static void catch_drop(drop_t *d)
{
    if (!d || d->cloud) return;
    const catalog_item_t *item = game_catalog_get(d->type);
    if (!item) return;
    if (s_app.collected >= TRAY_CAPACITY) {
        finish_round(false, FAIL_TRAY_FULL);
        return;
    }
    d->active = false;
    if (d->img) {
        lv_obj_del(d->img);
        d->img = NULL;
    }
    if (s_app.drop_used > 0) s_app.drop_used--;

    s_app.collected++;
    s_app.combo++;
    if (s_app.combo > s_app.max_combo) s_app.max_combo = s_app.combo;
    s_app.round_coins += item->score + s_app.combo * 10;
    mark_seen(d->type);

    int slot = s_app.collected - 1;
    if (slot >= 0 && slot < TRAY_CAPACITY && s_app.tray_slots[slot]) {
        lv_img_set_src(s_app.tray_slots[slot], item->img);
        lv_obj_clear_flag(s_app.tray_slots[slot], LV_OBJ_FLAG_HIDDEN);
    }
    char buf[96];
    if (item->wish_item) {
        snprintf(buf, sizeof(buf), "%s入怀 · 福愿 +%d", item->name, item->score + s_app.combo * 10);
        show_toast(buf, 1100);
        sdgoods_audio_sfx_levelup();
    } else {
        snprintf(buf, sizeof(buf), "接住%s · +%d", item->name, item->score + s_app.combo * 10);
        show_toast(buf, 650);
        sdgoods_audio_sfx_coin();
    }
    update_hud();
    if (s_app.collected >= ROUND_ITEM_COUNT) finish_round(true, FAIL_NONE);
}

static void miss_drop(drop_t *d)
{
    if (d->img) {
        lv_obj_del(d->img);
        d->img = NULL;
    }
    d->active = false;
    if (s_app.drop_used > 0) s_app.drop_used--;
    if (d->cloud) return;
    s_app.missed++;
    s_app.combo = 0;
    update_hud();
    if (s_app.missed >= MAX_MISSES) finish_round(false, FAIL_MISSES);
    else show_toast("哎呀 · 福物溜走了", 600);
}

static void trigger_lightning(void)
{
    if (s_app.round_state != ROUND_PLAYING) return;
    s_app.cloud_hit = true;
    s_app.round_state = ROUND_LIGHTNING;
    s_app.fail_reason = FAIL_LIGHTNING;
    s_app.lightning_until_ms = esp_timer_get_time() / 1000 + 680;
    clear_drops();
    if (s_app.lightning_overlay) {
        lv_obj_del(s_app.lightning_overlay);
        s_app.lightning_overlay = NULL;
    }
    s_app.lightning_overlay = lv_obj_create(s_app.pages[PAGE_PLAY]);
    lv_obj_set_pos(s_app.lightning_overlay, 0, 0);
    lv_obj_set_size(s_app.lightning_overlay, SCREEN_W, SCREEN_H);
    lv_obj_set_style_bg_color(s_app.lightning_overlay, COL_GOLD_L, 0);
    lv_obj_set_style_bg_opa(s_app.lightning_overlay, LV_OPA_80, 0);
    lv_obj_set_style_border_width(s_app.lightning_overlay, 0, 0);
    lv_obj_set_style_pad_all(s_app.lightning_overlay, 0, 0);
    lv_obj_clear_flag(s_app.lightning_overlay, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    make_image(s_app.lightning_overlay, &img_fx_lightning, 110, 38, 256);
    make_center_label(s_app.lightning_overlay, "天雷击中托盘", &cn_font_16, COL_DEEP, 274);
    lv_obj_move_foreground(s_app.lightning_overlay);
    sdgoods_audio_sfx_flap();
}

static void update_drops(int dt_ms)
{
    float dt = (float)dt_ms / 33.0f;
    int tray_center = (int)s_app.tray_x + TRAY_GROUP_W / 2;
    for (int i = 0; i < MAX_DROPS; ++i) {
        drop_t *d = &s_app.drops[i];
        if (!d->active || !d->img) continue;
        d->y += d->vy * dt;
        d->phase += 0.05f * dt;
        d->x = d->base_x + sinf(d->phase) * d->sway;
        float half_w = d->cloud ? DROP_CLOUD_W * 0.5f : DROP_ITEM_SIZE * 0.5f;
        if (d->x < 8.0f + half_w) d->x = 8.0f + half_w;
        if (d->x > SCREEN_W - 8.0f - half_w) d->x = SCREEN_W - 8.0f - half_w;
        lv_obj_set_pos(d->img, (int)d->x, (int)d->y);

        float bottom = d->y + (float)d->size;
        float center = d->x + (d->cloud ? DROP_CLOUD_W * 0.5f : DROP_ITEM_SIZE * 0.5f);
        bool overlap_x = fabsf(center - (float)tray_center) <= (float)TRAY_CATCH_HALF_W;
        if (bottom >= TRAY_CATCH_Y && d->y < TRAY_CATCH_Y + 55) {
            if (d->cloud) {
                if (overlap_x) { trigger_lightning(); return; }
            } else if (overlap_x) {
                catch_drop(d);
                if (s_app.round_state != ROUND_PLAYING) return;
                continue;
            }
        }
        if (s_app.round_state == ROUND_PLAYING && d->y > SCREEN_H + 20) {
            miss_drop(d);
            if (s_app.round_state != ROUND_PLAYING) return;
        }
    }
}

static void update_tray_from_touch(void)
{
    if (sdgoods_touch_get_state() != LV_INDEV_STATE_PRESSED) return;
    lv_point_t p;
    sdgoods_touch_get_point(&p);
    /* The whole screen is the control surface.  The tray may hang half off
     * either edge, so an item dropping at x=0 / x=360 is still catchable. */
    float cx = (float)p.x;
    if (cx < 0.0f) cx = 0.0f;
    if (cx > (float)SCREEN_W) cx = (float)SCREEN_W;
    float x = cx - TRAY_GROUP_W * 0.5f;
    s_app.tray_x = x;
    lv_obj_set_x(s_app.tray_group, (int)x);
}

static void game_frame(int64_t now_us)
{
    if (s_app.page != PAGE_PLAY || s_app.round_state != ROUND_PLAYING) return;
    if (s_app.last_frame_us == 0) { s_app.last_frame_us = now_us; return; }
    int64_t delta_us = now_us - s_app.last_frame_us;
    if (delta_us < (int64_t)FRAME_MS * 1000) return;
    s_app.last_frame_us = now_us;
    int dt_ms = (int)(delta_us / 1000);
    if (dt_ms > 90) dt_ms = 90;

    s_app.round_elapsed_ms += dt_ms;
    s_app.next_spawn_ms -= dt_ms;
    s_app.next_cloud_ms -= dt_ms;
    update_tray_from_touch();

    if (s_app.next_spawn_ms <= 0 && s_app.round_plan_idx < ROUND_ITEM_COUNT) {
        spawn_next_collectible();
        s_app.next_spawn_ms = 1150 + (int64_t)(esp_random() % 500u);
    }
    if (s_app.next_cloud_ms <= 0) {
        int clouds = 0;
        for (int i = 0; i < MAX_DROPS; ++i) if (s_app.drops[i].active && s_app.drops[i].cloud) clouds++;
        if (clouds < 2) spawn_drop(ITEM_COUNT, true);
        s_app.next_cloud_ms = 3300 + (int64_t)(esp_random() % 1900u);
    }

    update_drops(dt_ms);
    if (s_app.round_state != ROUND_PLAYING) return;
    if (s_app.round_elapsed_ms >= ROUND_MS) {
        finish_round(s_app.collected >= ROUND_ITEM_COUNT, s_app.collected >= ROUND_ITEM_COUNT ? FAIL_NONE : FAIL_TIME);
        return;
    }
    update_hud();
    if (s_app.toast && s_app.toast_until_ms > 0 && now_us / 1000 > s_app.toast_until_ms) {
        lv_obj_add_flag(s_app.toast, LV_OBJ_FLAG_HIDDEN);
        s_app.toast_until_ms = 0;
    }
}

static void wish_frame(void)
{
    if (s_app.page != PAGE_WISH_ANIM || !s_app.wish_animating) return;
    s_app.anim_ms += FRAME_MS;
    float t = (float)s_app.anim_ms / 4200.0f;
    if (t > 1.0f) t = 1.0f;
    float ease = 1.0f - powf(1.0f - t, 3.0f);

    int lx = 168 + (int)(sinf(t * 6.2f) * 14.0f);
    int ly = 210 - (int)(152.0f * ease);
    lv_obj_set_pos(s_app.wish_lantern[0], lx, ly);
    lv_img_set_zoom(s_app.wish_lantern[0], (uint16_t)(130 + (int)(95.0f * ease)));

    int lx1 = 140 + (int)(sinf(t * 5.0f + 1.3f) * 10.0f);
    int ly1 = 220 - (int)(150.0f * ease);
    lv_obj_set_pos(s_app.wish_lantern[1], lx1, ly1);
    lv_img_set_zoom(s_app.wish_lantern[1], (uint16_t)(105 + (int)(80.0f * ease)));

    int lx2 = 202 + (int)(sinf(t * 5.6f + 2.1f) * 12.0f);
    int ly2 = 225 - (int)(155.0f * ease);
    lv_obj_set_pos(s_app.wish_lantern[2], lx2, ly2);
    lv_img_set_zoom(s_app.wish_lantern[2], (uint16_t)(92 + (int)(75.0f * ease)));

    float kt = t < 0.12f ? 0.0f : (t - 0.12f) / 0.66f;
    if (kt > 1.0f) kt = 1.0f;
    float ke = 1.0f - powf(1.0f - kt, 3.0f);
    int kx = 168 + (int)(92.0f * ke);
    int ky = 274 + (int)(30.0f * ke) + (int)(sinf(kt * 3.1415926f) * -18.0f);
    lv_obj_set_pos(s_app.wish_koi, kx, ky);
    lv_img_set_zoom(s_app.wish_koi, (uint16_t)(140 + (int)(35.0f * ke)));

    if (kt > 0.55f) {
        float rt = (kt - 0.55f) / 0.45f;
        for (int i = 0; i < 3; ++i) {
            float rr = rt - i * 0.12f;
            if (rr < 0.0f) rr = 0.0f;
            if (rr > 1.0f) rr = 1.0f;
            int rw = 26 + (int)(64.0f * rr) + i * 10;
            int rh = 8 + (int)(20.0f * rr) + i * 3;
            lv_obj_set_pos(s_app.wish_ripple[i], 258 - rw / 2, 308 - rh / 2);
            lv_obj_set_size(s_app.wish_ripple[i], rw, rh);
            lv_obj_clear_flag(s_app.wish_ripple[i], LV_OBJ_FLAG_HIDDEN);
            lv_obj_set_style_border_opa(s_app.wish_ripple[i], (lv_opa_t)(180 * (1.0f - rr)), 0);
        }
    }

    if (t >= 1.0f) {
        s_app.wish_animating = false;
        char buf[96];
        snprintf(buf, sizeof(buf), "%s · 已随灯火上达", wish_name(s_app.selected_wish));
        lv_label_set_text(s_app.wish_status, buf);
        lv_obj_clear_flag(s_app.wish_done_btn, LV_OBJ_FLAG_HIDDEN);
        for (int i = 0; i < 3; ++i) {
            lv_obj_set_style_border_opa(s_app.wish_ripple[i], LV_OPA_TRANSP, 0);
        }
        sdgoods_audio_sfx_levelup();
    }
}

static void reset_round_visuals(void)
{
    clear_drops();
    if (s_app.lightning_overlay) {
        lv_obj_del(s_app.lightning_overlay);
        s_app.lightning_overlay = NULL;
    }
    s_app.collected = 0;
    s_app.missed = 0;
    s_app.combo = 0;
    s_app.max_combo = 0;
    s_app.round_coins = 0;
    s_app.round_elapsed_ms = 0;
    s_app.round_plan_idx = 0;
    s_app.cloud_hit = false;
    s_app.paused_by_shell = false;
    s_app.fail_reason = FAIL_NONE;
    s_app.next_spawn_ms = 450;
    s_app.next_cloud_ms = 1600 + (int64_t)(esp_random() % 900u);
    s_app.tray_x = (float)(SCREEN_W - TRAY_GROUP_W) / 2.0f;
    lv_obj_set_x(s_app.tray_group, (int)s_app.tray_x);
    if (s_app.pause_overlay) lv_obj_add_flag(s_app.pause_overlay, LV_OBJ_FLAG_HIDDEN);
    update_hud();
    set_wish_effect_text();
}

static void start_round(void)
{
    reset_round_visuals();
    game_catalog_pick_round(s_app.round_types);
    s_app.round_hidden_type = ITEM_KOI;
    for (int i = 0; i < ROUND_TYPE_COUNT; ++i) {
        if (game_catalog_get(s_app.round_types[i])->wish_item) s_app.round_hidden_type = s_app.round_types[i];
        for (int j = 0; j < COPIES_PER_TYPE; ++j) {
            s_app.round_plan[i * COPIES_PER_TYPE + j] = s_app.round_types[i];
        }
    }
    for (int i = ROUND_ITEM_COUNT - 1; i > 0; --i) {
        int j = (int)(esp_random() % (uint32_t)(i + 1));
        item_type_t t = s_app.round_plan[i];
        s_app.round_plan[i] = s_app.round_plan[j];
        s_app.round_plan[j] = t;
    }
    s_app.next_round_coin_x2 = s_app.pending_coin_x2;
    s_app.next_round_score_pct = s_app.pending_score_pct;
    s_app.pending_coin_x2 = 0;
    s_app.pending_score_pct = 0;
    if (s_app.free_replays > 0) s_app.free_replays--;
    s_app.round_state = ROUND_PLAYING;
    s_app.last_frame_us = 0;
    s_app.toast_until_ms = 0;
    if (s_app.toast) lv_obj_add_flag(s_app.toast, LV_OBJ_FLAG_HIDDEN);
    show_page(PAGE_PLAY);
    set_wish_effect_text();
    update_hud();
    ESP_LOGI(TAG, "round start: %s / %s / %s",
             game_catalog_get(s_app.round_types[0])->name,
             game_catalog_get(s_app.round_types[1])->name,
             game_catalog_get(s_app.round_types[2])->name);
}

static void finish_round(bool success, fail_reason_t reason)
{
    if (s_app.round_state == ROUND_SUCCESS || s_app.round_state == ROUND_FAIL) return;
    s_app.round_state = success ? ROUND_SUCCESS : ROUND_FAIL;
    s_app.fail_reason = reason;
    clear_drops();

    int earned = s_app.round_coins;
    if (s_app.next_round_coin_x2) earned *= 2;
    if (s_app.next_round_score_pct) earned += earned / 2;
    if (earned < 0) earned = 0;
    uint32_t old_best = s_app.best_collected;
    s_app.total_coins += (uint32_t)earned;
    s_app.round_coins = earned;
    s_app.last_new_record = (uint32_t)s_app.collected > old_best;
    if (success) {
        s_app.wins++;
        if ((uint32_t)s_app.collected > s_app.best_collected) s_app.best_collected = s_app.collected;
        if (!s_app.cloud_hit) s_app.safe_rounds++;
    }
    stats_save();
    update_result(success, reason);
    show_page(PAGE_RESULT);
    if (success) sdgoods_audio_sfx_levelup();
}

static void wish_select(wish_type_t wish)
{
    s_app.selected_wish = wish;
    for (int i = 0; i < 3; ++i) {
        if (!s_app.wish_cards[i]) continue;
        bool on = (i == (int)wish);
        lv_obj_set_style_border_width(s_app.wish_cards[i], on ? 3 : 1, 0);
        lv_obj_set_style_border_color(s_app.wish_cards[i], on ? COL_RED : COL_GOLD, 0);
        lv_obj_set_style_bg_opa(s_app.wish_cards[i], on ? LV_OPA_COVER : LV_OPA_70, 0);
        if (s_app.wish_check[i]) {
            if (on) lv_obj_clear_flag(s_app.wish_check[i], LV_OBJ_FLAG_HIDDEN);
            else lv_obj_add_flag(s_app.wish_check[i], LV_OBJ_FLAG_HIDDEN);
        }
    }
}

static void enter_wish_animation(void)
{
    s_app.wish_animating = true;
    s_app.anim_ms = 0;
    lv_obj_add_flag(s_app.wish_done_btn, LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_pos(s_app.wish_lantern[0], 168, 210);
    lv_obj_set_pos(s_app.wish_lantern[1], 140, 220);
    lv_obj_set_pos(s_app.wish_lantern[2], 202, 225);
    lv_img_set_zoom(s_app.wish_lantern[0], 130);
    lv_img_set_zoom(s_app.wish_lantern[1], 105);
    lv_img_set_zoom(s_app.wish_lantern[2], 92);
    lv_obj_set_pos(s_app.wish_koi, 168, 274);
    lv_img_set_zoom(s_app.wish_koi, 140);
    for (int i = 0; i < 3; ++i) {
        if (s_app.wish_ripple[i]) lv_obj_add_flag(s_app.wish_ripple[i], LV_OBJ_FLAG_HIDDEN);
    }
    char buf[96];
    snprintf(buf, sizeof(buf), "%s · 心愿正在升空", wish_name(s_app.selected_wish));
    lv_label_set_text(s_app.wish_status, buf);
    show_page(PAGE_WISH_ANIM);
    sdgoods_audio_sfx_flap();
}

static void apply_wish(wish_type_t wish)
{
    switch (wish) {
        case WISH_DOUBLE: s_app.pending_coin_x2 = 1; s_app.pending_score_pct = 0; break;
        case WISH_SCORE: s_app.pending_score_pct = 1; s_app.pending_coin_x2 = 0; break;
        case WISH_REPLAY: s_app.free_replays += 2; break;
    }
    if (s_app.round_hidden_type == ITEM_KOI) s_app.koi_wish = 1;
    if (s_app.round_hidden_type == ITEM_SKY_LANTERN) s_app.lantern_wish = 1;
    stats_save();
    update_home();
    show_page(PAGE_HOME);
}

/* ------------------------------- callbacks ------------------------------- */
static void cb_start(void *ud) { (void)ud; start_round(); }
static void cb_library(void *ud) { (void)ud; show_page(PAGE_LIBRARY); }
static void cb_achieve(void *ud) { (void)ud; show_page(PAGE_ACHIEVE); }
static void cb_home(void *ud) { (void)ud; s_app.round_state = ROUND_IDLE; clear_drops(); update_home(); show_page(PAGE_HOME); }
static void cb_back_home(void *ud) { (void)ud; update_home(); show_page(PAGE_HOME); }
static void cb_wish_choice(void *ud) { (void)ud; wish_select(s_app.selected_wish); show_page(PAGE_WISH_CHOICE); }
static void cb_pause(void *ud)
{
    (void)ud;
    if (s_app.round_state != ROUND_PLAYING) return;
    s_app.round_state = ROUND_PAUSED;
    s_app.paused_by_shell = false;
    lv_obj_clear_flag(s_app.pause_overlay, LV_OBJ_FLAG_HIDDEN);
}
static void cb_continue(void *ud)
{
    (void)ud;
    if (s_app.round_state != ROUND_PAUSED) return;
    s_app.round_state = ROUND_PLAYING;
    s_app.paused_by_shell = false;
    s_app.last_frame_us = 0;
    lv_obj_add_flag(s_app.pause_overlay, LV_OBJ_FLAG_HIDDEN);
}
static void cb_restart(void *ud) { (void)ud; start_round(); }
static void cb_replay(void *ud) { (void)ud; start_round(); }
static void cb_wish_double(void *ud) { (void)ud; wish_select(WISH_DOUBLE); }
static void cb_wish_score(void *ud) { (void)ud; wish_select(WISH_SCORE); }
static void cb_wish_replay(void *ud) { (void)ud; wish_select(WISH_REPLAY); }
static void cb_commit_wish(void *ud) { (void)ud; enter_wish_animation(); }
static void cb_finish_wish(void *ud) { (void)ud; apply_wish(s_app.selected_wish); }
static void cb_settings(void *ud) { (void)ud; sdgoods_cc_open(); }
static void cb_filter(void *ud) { s_app.lib_filter = (lib_filter_t)(intptr_t)ud; update_library(); }
static void cb_daily(void *ud)
{
    (void)ud;
    if (s_app.checkin_claimed) {
        lv_label_set_text(s_app.home_toast, "今日福气已经领过啦");
    } else {
        s_app.checkin_claimed = true;
        s_app.total_coins += 88;
        stats_save();
        update_home();
        lv_label_set_text(s_app.home_toast, "每日签到 +88 元宝");
    }
    lv_obj_clear_flag(s_app.home_toast, LV_OBJ_FLAG_HIDDEN);
    s_app.home_toast_until = esp_timer_get_time() / 1000 + 1400;
}

static void on_menu_exit(void)
{
    s_app.round_state = ROUND_IDLE;
    clear_drops();
    if (s_app.lightning_overlay) {
        lv_obj_del(s_app.lightning_overlay);
        s_app.lightning_overlay = NULL;
    }
    update_home();
    show_page(PAGE_HOME);
}

static void on_shell_pause(void)
{
    if (s_app.round_state == ROUND_PLAYING) {
        s_app.round_state = ROUND_PAUSED;
        s_app.paused_by_shell = true;
        lv_obj_clear_flag(s_app.pause_overlay, LV_OBJ_FLAG_HIDDEN);
    }
}

static void on_shell_resume(void)
{
    if (s_app.round_state == ROUND_PAUSED && s_app.paused_by_shell) {
        s_app.round_state = ROUND_PLAYING;
        s_app.paused_by_shell = false;
        s_app.last_frame_us = 0;
        lv_obj_add_flag(s_app.pause_overlay, LV_OBJ_FLAG_HIDDEN);
    }
}

/* ------------------------------- page build ------------------------------- */
static void build_home(void)
{
    lv_obj_t *p = s_app.pages[PAGE_HOME] = make_page();

    make_image(p, &img_avatar, 18, 10, 184);
    make_label(p, "福气满满", &cn_font_12, COL_DEEP, 70, 14);
    make_image(p, &img_icon_flower_coin, 70, 34, 96);
    s_app.home_coins = make_label(p, "0", &cn_font_12, COL_DEEP, 89, 35);
    make_icon_button(p, &img_icon_gear, 316, 14, 26, 138, cb_settings, NULL);
    make_image(p, &img_title_jie_fu_na_cai, 75, 48, 224);

    s_app.home_group = lv_obj_create(p);
    lv_obj_set_size(s_app.home_group, 195, 173);
    lv_obj_set_pos(s_app.home_group, 82, 112);
    lv_obj_set_style_bg_opa(s_app.home_group, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(s_app.home_group, 0, 0);
    lv_obj_set_style_pad_all(s_app.home_group, 0, 0);
    lv_obj_clear_flag(s_app.home_group, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    make_image(s_app.home_group, &img_hero, 0, 0, 227);

    lv_obj_t *start = make_button(p, "开始游戏", 96, 232, 168, 38, true, cb_start, NULL);
    make_image(start, &img_icon_flower_reward, 12, 10, 105);
    lv_obj_t *slbl = lv_obj_get_child(start, 0);
    if (slbl) lv_obj_align(slbl, LV_ALIGN_CENTER, 9, 0);

    make_nav_button(p, &img_icon_calendar, "每日签到", 58, 280, 50, cb_daily, NULL);
    make_nav_button(p, &img_icon_book, "图鉴", 126, 280, 50, cb_library, NULL);
    make_nav_button(p, &img_icon_medal, "成就", 194, 280, 50, cb_achieve, NULL);
    make_nav_button(p, &img_icon_gear, "设置", 262, 280, 50, cb_settings, NULL);

    s_app.home_toast = make_center_label(p, "", &cn_font_12, COL_RED, 212);
    lv_obj_set_width(s_app.home_toast, 250);
    lv_obj_align(s_app.home_toast, LV_ALIGN_TOP_MID, 0, 212);
    lv_obj_set_style_bg_color(s_app.home_toast, COL_CREAM, 0);
    lv_obj_set_style_bg_opa(s_app.home_toast, LV_OPA_80, 0);
    lv_obj_set_style_radius(s_app.home_toast, 9, 0);
    lv_obj_set_style_pad_ver(s_app.home_toast, 3, 0);
    lv_obj_add_flag(s_app.home_toast, LV_OBJ_FLAG_HIDDEN);
}

static void build_game(void)
{
    lv_obj_t *p = s_app.pages[PAGE_PLAY] = make_page();
    s_app.game_page = p;

    s_app.tray_group = lv_obj_create(p);
    lv_obj_set_size(s_app.tray_group, TRAY_GROUP_W, TRAY_GROUP_H);
    lv_obj_set_pos(s_app.tray_group, 90, 210);
    lv_obj_set_style_bg_opa(s_app.tray_group, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(s_app.tray_group, 0, 0);
    lv_obj_set_style_pad_all(s_app.tray_group, 0, 0);
    lv_obj_clear_flag(s_app.tray_group, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);

    s_app.tray_hero = make_image(s_app.tray_group, &img_hero, 5, 0, 198);

    for (int i = 0; i < TRAY_CAPACITY; ++i) {
        int col = i % 3;
        int row = i / 3;
        lv_obj_t *img = make_image(s_app.tray_group, &img_item_coin,
                                   (TRAY_GROUP_W - 3 * 32) / 2 + col * 32,
                                   -8 + row * 22, 120);
        lv_obj_add_flag(img, LV_OBJ_FLAG_HIDDEN);
        s_app.tray_slots[i] = img;
    }

    s_app.drop_layer = lv_obj_create(p);
    lv_obj_set_pos(s_app.drop_layer, 0, 0);
    lv_obj_set_size(s_app.drop_layer, SCREEN_W, SCREEN_H);
    lv_obj_set_style_bg_opa(s_app.drop_layer, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(s_app.drop_layer, 0, 0);
    lv_obj_set_style_pad_all(s_app.drop_layer, 0, 0);
    lv_obj_clear_flag(s_app.drop_layer, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);

    lv_obj_t *time_panel = make_panel(p, 8, 16, 92, 30, COL_CREAM);
    lv_obj_set_style_radius(time_panel, 15, 0);
    make_image(time_panel, &img_icon_clock, 8, 5, 84);
    s_app.hud_time = make_label(time_panel, "01:00", &si_yuan_black_fn_12, COL_DEEP, 33, 7);

    make_image(p, &img_icon_flower_coin, 122, 21, 112);
    s_app.hud_score = make_label(p, "0", &cn_font_16, COL_DEEP, 145, 22);

    make_icon_button(p, &img_icon_pause, 318, 16, 30, 160, cb_pause, NULL);

    lv_obj_t *info = make_panel(p, 92, 54, 176, 62, COL_CREAM);
    lv_obj_set_style_radius(info, 14, 0);
    make_center_label_in(info, "收集所有掉落物", &cn_font_12, COL_DEEP, 5);
    make_center_label_in(info, "（最多掉落3个）", &cn_font_12, COL_TEAL, 22);
    s_app.hud_misses = make_center_label_in(info, "0/3", &cn_font_16, COL_RED, 37);
    make_image(info, &img_item_koi, 146, 18, 96);

    s_app.hud_effect = make_center_label(p, "", &cn_font_12, COL_RED, 154);
    lv_obj_set_width(s_app.hud_effect, 300);
    lv_obj_align(s_app.hud_effect, LV_ALIGN_TOP_MID, 0, 154);

    s_app.toast = make_center_label(p, "", &cn_font_12, COL_RED, 170);
    lv_obj_set_width(s_app.toast, 280);
    lv_obj_align(s_app.toast, LV_ALIGN_TOP_MID, 0, 170);
    lv_obj_set_style_bg_color(s_app.toast, COL_CREAM, 0);
    lv_obj_set_style_bg_opa(s_app.toast, LV_OPA_80, 0);
    lv_obj_set_style_radius(s_app.toast, 10, 0);
    lv_obj_set_style_pad_ver(s_app.toast, 3, 0);
    lv_obj_add_flag(s_app.toast, LV_OBJ_FLAG_HIDDEN);

    lv_obj_t *hint = make_panel(p, 70, 316, 220, 22, COL_CREAM);
    lv_obj_set_style_radius(hint, 12, 0);
    lv_obj_set_style_bg_opa(hint, LV_OPA_70, 0);
    lv_obj_set_style_border_width(hint, 1, 0);
    make_center_label_in(hint, "←  全屏滑动，控制托盘  →", &cn_font_12, COL_DEEP, 2);

    s_app.pause_overlay = lv_obj_create(p);
    lv_obj_set_pos(s_app.pause_overlay, 0, 0);
    lv_obj_set_size(s_app.pause_overlay, SCREEN_W, SCREEN_H);
    lv_obj_set_style_bg_color(s_app.pause_overlay, lv_color_hex(0x182B2D), 0);
    lv_obj_set_style_bg_opa(s_app.pause_overlay, LV_OPA_70, 0);
    lv_obj_set_style_border_width(s_app.pause_overlay, 0, 0);
    lv_obj_set_style_pad_all(s_app.pause_overlay, 0, 0);
    lv_obj_clear_flag(s_app.pause_overlay, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(s_app.pause_overlay, LV_OBJ_FLAG_HIDDEN);

    lv_obj_t *panel = make_panel(s_app.pause_overlay, 50, 58, 260, 244, COL_CREAM);
    lv_obj_set_style_radius(panel, 24, 0);
    make_image(panel, &img_floral_corner, -10, -22, 230);
    make_center_label_in(panel, "暂停游戏", &cn_font_16, COL_DEEP, 16);
    make_center_label_in(panel, "让福气先歇一歇", &cn_font_12, COL_TEAL, 45);
    make_wide_icon_button(panel, &img_icon_play, "继续游戏", 30, 68, 200, 40, cb_continue, NULL);
    make_wide_icon_button(panel, &img_icon_replay, "重新开始", 30, 118, 200, 40, cb_restart, NULL);
    make_wide_icon_button(panel, &img_icon_home, "返回首页", 30, 168, 200, 40, cb_home, NULL);
    make_icon_button(s_app.pause_overlay, &img_icon_close, 302, 64, 26, 140, cb_continue, NULL);
}

static void build_library(void)
{
    lv_obj_t *p = s_app.pages[PAGE_LIBRARY] = make_page();
    make_icon_button(p, &img_icon_back, 24, 28, 28, 140, cb_back_home, NULL);
    make_center_label(p, "图  鉴", &cn_font_16, COL_DEEP, 24);

    static const char *tabs[4] = { "全部", "常规", "珍稀", "隐藏" };
    for (int i = 0; i < 4; ++i) {
        s_app.lib_tab[i] = make_button(p, tabs[i], 38 + i * 70, 60, 64, 24, false,
                                       cb_filter, (void *)(intptr_t)i);
        lv_obj_t *lbl = lv_obj_get_child(s_app.lib_tab[i], 0);
        if (lbl) lv_obj_set_style_text_font(lbl, &cn_font_12, 0);
    }

    for (int i = 0; i < CATALOG_COUNT; ++i) {
        lv_obj_t *card = lv_obj_create(p);
        lv_obj_set_size(card, 60, 44);
        lv_obj_set_style_bg_color(card, COL_CREAM, 0);
        lv_obj_set_style_bg_opa(card, LV_OPA_70, 0);
        lv_obj_set_style_border_width(card, 1, 0);
        lv_obj_set_style_border_color(card, COL_TEAL, 0);
        lv_obj_set_style_radius(card, 9, 0);
        lv_obj_set_style_pad_all(card, 0, 0);
        lv_obj_clear_flag(card, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
        s_app.lib_card[i] = card;

        s_app.lib_icon[i] = make_image(card, g_game_catalog[i].img, 15, 1, 120);
        s_app.lib_name[i] = make_label(card, g_game_catalog[i].name, &cn_font_12, COL_DEEP, 0, 29);
        lv_obj_set_width(s_app.lib_name[i], 60);
        lv_obj_set_style_text_align(s_app.lib_name[i], LV_TEXT_ALIGN_CENTER, 0);

        s_app.lib_badge[i] = make_label(card, "新", &cn_font_12, COL_CREAM, 43, 1);
        lv_obj_set_style_bg_color(s_app.lib_badge[i], COL_RED, 0);
        lv_obj_set_style_bg_opa(s_app.lib_badge[i], LV_OPA_COVER, 0);
        lv_obj_set_style_radius(s_app.lib_badge[i], 6, 0);
        lv_obj_set_style_pad_all(s_app.lib_badge[i], 1, 0);
    }

    s_app.lib_progress = make_center_label(p, "收集进度 0/17", &cn_font_12, COL_DEEP, 328);
    lv_obj_set_width(s_app.lib_progress, 240);
    lv_obj_align(s_app.lib_progress, LV_ALIGN_TOP_MID, 0, 328);
    s_app.lib_bar = lv_bar_create(p);
    lv_obj_set_pos(s_app.lib_bar, 112, 344);
    lv_obj_set_size(s_app.lib_bar, 136, 8);
    lv_obj_set_style_bg_color(s_app.lib_bar, COL_CREAM, 0);
    lv_obj_set_style_bg_opa(s_app.lib_bar, LV_OPA_80, 0);
    lv_obj_set_style_border_width(s_app.lib_bar, 1, 0);
    lv_obj_set_style_border_color(s_app.lib_bar, COL_GOLD, 0);
    lv_obj_set_style_radius(s_app.lib_bar, 4, 0);
    lv_obj_set_style_bg_color(s_app.lib_bar, COL_TEAL, LV_PART_INDICATOR);
    lv_obj_set_style_radius(s_app.lib_bar, 4, LV_PART_INDICATOR);
    lv_bar_set_range(s_app.lib_bar, 0, CATALOG_COUNT);
    lv_bar_set_value(s_app.lib_bar, 0, LV_ANIM_OFF);
}

static void build_achievements(void)
{
    lv_obj_t *p = s_app.pages[PAGE_ACHIEVE] = make_page();
    make_icon_button(p, &img_icon_back, 65, 48, 30, 132, cb_back_home, NULL);
    make_center_label(p, "成 就", &cn_font_16, COL_DEEP, 48);
    s_app.ach_summary = make_center_label(p, "福气正在积攒", &cn_font_12, COL_TEAL, 80);
    lv_obj_set_width(s_app.ach_summary, 260);
    lv_obj_align(s_app.ach_summary, LV_ALIGN_TOP_MID, 0, 80);

    static const char *names[6] = { "初接福缘", "接福达人", "福气满盈", "御雷有术", "锦鲤入梦", "灯愿上达" };
    const lv_img_dsc_t *icons[6] = { &img_icon_medal, &img_item_knot, &img_icon_flower_coin,
                                     &img_fx_lightning, &img_item_koi, &img_item_sky_lantern };
    for (int i = 0; i < 6; ++i) {
        int col = i % 2;
        int row = i / 2;
        lv_obj_t *card = make_panel(p, 65 + col * 116, 107 + row * 67, 108, 58, COL_CREAM);
        lv_obj_set_style_radius(card, 12, 0);
        make_image(card, icons[i], 5, 8, 135);
        make_label(card, names[i], &cn_font_12, COL_DEEP, 35, 9);
        s_app.ach_states[i] = make_label(card, "未达成", &cn_font_12, COL_TEAL, 35, 32);
        s_app.ach_cards[i] = card;
    }
}

static void build_help(void)
{
    lv_obj_t *p = s_app.pages[PAGE_HELP] = make_page();
    make_icon_button(p, &img_icon_back, 65, 48, 30, 132, cb_back_home, NULL);
    make_center_label(p, "玩 法", &cn_font_16, COL_DEEP, 48);
    lv_obj_t *panel = make_panel(p, 62, 91, 236, 218, COL_CREAM);
    lv_obj_t *txt = make_label(panel,
        "左右滑动少女与托盘，接住福物。\n\n"
        "每轮随机 2 件常规福物 + 锦鲤或孔明灯，三种各落 2 件。\n\n"
        "漏接 3 件、时间耗尽或托盘放满，挑战结束。\n\n"
        "乌云必会出现，若被闪电击中，立即失败。\n\n"
        "集齐 6 件可达成成就，并到许愿页放飞孔明灯、送锦鲤入塘。",
        &cn_font_12, COL_DEEP, 14, 14);
    lv_obj_set_width(txt, 208);
    lv_label_set_long_mode(txt, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_line_space(txt, 2, 0);
}

static void build_result(void)
{
    lv_obj_t *p = s_app.pages[PAGE_RESULT] = make_page();

    s_app.result_banner_ok = make_image(p, &img_banner_fuqi_manman, 60, 12, 256);
    s_app.result_banner_fail = make_image(p, &img_banner_xifu_zailai, 60, 12, 256);
    lv_obj_add_flag(s_app.result_banner_fail, LV_OBJ_FLAG_HIDDEN);
    lv_obj_t *hero_group = lv_obj_create(p);
    lv_obj_set_pos(hero_group, 105, 68);
    lv_obj_set_size(hero_group, 150, 132);
    lv_obj_set_style_bg_opa(hero_group, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(hero_group, 0, 0);
    lv_obj_set_style_pad_all(hero_group, 0, 0);
    lv_obj_clear_flag(hero_group, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    make_image(hero_group, &img_hero, 0, 0, 174);

    s_app.result_state = make_center_label(p, "", &cn_font_12, COL_DEEP, 78);
    lv_obj_set_width(s_app.result_state, 250);
    lv_obj_set_height(s_app.result_state, 18);
    lv_obj_align(s_app.result_state, LV_ALIGN_TOP_MID, 0, 78);
    lv_obj_set_style_bg_color(s_app.result_state, COL_CREAM, 0);
    lv_obj_set_style_bg_opa(s_app.result_state, LV_OPA_90, 0);
    lv_obj_set_style_radius(s_app.result_state, 9, 0);
    lv_obj_set_style_border_width(s_app.result_state, 1, 0);
    lv_obj_set_style_border_color(s_app.result_state, COL_GOLD, 0);
    lv_obj_set_style_text_align(s_app.result_state, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_pad_top(s_app.result_state, 3, 0);
    lv_obj_move_foreground(s_app.result_state);

    lv_obj_t *stats = make_panel(p, 48, 116, 264, 74, COL_CREAM);
    s_app.result_collect = make_label(stats, "本次收集  0/6", &cn_font_12, COL_DEEP, 16, 8);
    s_app.result_time = make_label(stats, "剩余时间  00:00", &cn_font_12, COL_DEEP, 16, 28);
    s_app.result_combo = make_label(stats, "连击数  x0", &cn_font_12, COL_DEEP, 16, 48);

    lv_obj_t *score = make_panel(p, 48, 196, 264, 34, COL_GOLD_L);
    lv_obj_set_style_radius(score, 17, 0);
    make_image(score, &img_icon_flower_coin, 10, 5, 96);
    s_app.result_score = make_label(score, "0", &cn_font_16, COL_DEEP, 42, 8);
    s_app.result_record = make_label(score, "新纪录", &cn_font_12, COL_CREAM, 202, 8);
    lv_obj_set_style_bg_color(s_app.result_record, COL_RED, 0);
    lv_obj_set_style_bg_opa(s_app.result_record, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(s_app.result_record, 7, 0);
    lv_obj_set_style_pad_all(s_app.result_record, 2, 0);
    lv_obj_add_flag(s_app.result_record, LV_OBJ_FLAG_HIDDEN);

    lv_obj_t *rewards = make_panel(p, 48, 236, 264, 48, COL_CREAM);
    lv_obj_set_style_radius(rewards, 12, 0);
    make_label(rewards, "获得奖励", &cn_font_12, COL_DEEP, 100, 2);
    make_image(rewards, &img_item_ingot, 34, 15, 92);
    s_app.result_coin_reward = make_label(rewards, "x0", &cn_font_12, COL_DEEP, 48, 30);
    make_image(rewards, &img_icon_flower_reward, 112, 15, 96);
    s_app.result_flower_reward = make_label(rewards, "x0", &cn_font_12, COL_DEEP, 124, 30);
    make_image(rewards, &img_icon_scroll_reward, 192, 13, 88);
    s_app.result_scroll_reward = make_label(rewards, "x0", &cn_font_12, COL_DEEP, 204, 30);

    s_app.result_fail_reason = make_center_label(p, "", &cn_font_12, COL_RED, 292);
    lv_obj_set_width(s_app.result_fail_reason, 280);
    lv_obj_align(s_app.result_fail_reason, LV_ALIGN_TOP_MID, 0, 292);
    lv_obj_add_flag(s_app.result_fail_reason, LV_OBJ_FLAG_HIDDEN);

    make_button(p, "再玩一次", 80, 292, 92, 28, true, cb_replay, NULL);
    s_app.result_wish_btn = make_button(p, "成就许愿", 188, 292, 92, 28, false, cb_wish_choice, NULL);
    s_app.result_home_btn = make_button(p, "返回首页", 188, 292, 92, 28, false, cb_home, NULL);
    lv_obj_add_flag(s_app.result_home_btn, LV_OBJ_FLAG_HIDDEN);
}

static void build_wish_choice(void)
{
    lv_obj_t *p = s_app.pages[PAGE_WISH_CHOICE] = make_page();
    make_image(p, &img_banner_chengjiu, 60, 12, 256);

    lv_obj_t *ach = make_panel(p, 52, 78, 256, 56, COL_CREAM);
    lv_obj_set_style_radius(ach, 14, 0);
    s_app.wish_choice_medal = make_image(ach, &img_icon_medal_big, 8, 9, 184);
    make_label(ach, "接福达人", &cn_font_14, COL_DEEP, 58, 8);
    make_label(ach, "在一次游戏中收集 6 个物品", &cn_font_12, COL_TEAL, 58, 29);

    make_center_label(p, "许个愿吧！", &cn_font_16, COL_DEEP, 140);
    make_center_label(p, "请选择你想要的愿望", &cn_font_12, COL_TEAL, 164);

    const char *labels[3] = { "双倍元宝\n(x2)", "增加分数\n(+50%)", "再玩2次" };
    const lv_img_dsc_t *imgs[3] = { &img_item_ingot, &img_icon_flower_reward, &img_icon_play };
    void (*cbs[3])(void *) = { cb_wish_double, cb_wish_score, cb_wish_replay };
    for (int i = 0; i < 3; ++i) {
        lv_obj_t *card = lv_btn_create(p);
        lv_obj_set_pos(card, 64 + i * 80, 180);
        lv_obj_set_size(card, 72, 86);
        lv_obj_set_style_bg_color(card, COL_CREAM, 0);
        lv_obj_set_style_bg_opa(card, LV_OPA_80, 0);
        lv_obj_set_style_border_width(card, 1, 0);
        lv_obj_set_style_border_color(card, COL_GOLD, 0);
        lv_obj_set_style_radius(card, 13, 0);
        lv_obj_set_style_shadow_width(card, 3, 0);
        lv_obj_set_style_shadow_color(card, COL_DEEP, 0);
        lv_obj_set_style_shadow_opa(card, LV_OPA_20, 0);
        lv_obj_set_style_pad_all(card, 0, 0);
        make_image(card, imgs[i], 20, 6, 112);
        lv_obj_t *lbl = make_label(card, labels[i], &cn_font_12, COL_DEEP, 0, 44);
        lv_obj_set_width(lbl, 72);
        lv_obj_set_style_text_align(lbl, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_set_style_text_line_space(lbl, -3, 0);
        lv_obj_t *check = make_label(card, "已选", &cn_font_12, COL_CREAM, 46, 2);
        lv_obj_set_style_bg_color(check, COL_RED, 0);
        lv_obj_set_style_bg_opa(check, LV_OPA_COVER, 0);
        lv_obj_set_style_radius(check, 5, 0);
        lv_obj_set_style_pad_all(check, 1, 0);
        lv_obj_add_flag(check, LV_OBJ_FLAG_HIDDEN);
        s_app.wish_cards[i] = card;
        s_app.wish_check[i] = check;
        bind_tap(card, cbs[i], NULL);
    }
    make_button(p, "许  下", 110, 300, 140, 34, false, cb_commit_wish, NULL);
}

static void build_wish_anim(void)
{
    lv_obj_t *p = s_app.pages[PAGE_WISH_ANIM] = make_page();
    s_app.wish_bg = make_image(p, &img_bg_wish, 0, 0, 307);
    s_app.wish_title = make_center_label(p, "福愿上达", &cn_font_16, COL_DEEP, 26);
    lv_obj_set_width(s_app.wish_title, 240);
    lv_obj_align(s_app.wish_title, LV_ALIGN_TOP_MID, 0, 26);
    make_center_label(p, "孔明灯载愿 · 锦鲤入塘", &cn_font_12, COL_TEAL, 50);

    s_app.wish_hero = make_image(p, &img_hero, 42, 186, 174);
    s_app.wish_lantern[0] = make_image(p, &img_item_sky_lantern, 170, 232, 130);
    s_app.wish_lantern[1] = make_image(p, &img_item_sky_lantern, 140, 245, 105);
    s_app.wish_lantern[2] = make_image(p, &img_item_sky_lantern, 202, 248, 92);
    s_app.wish_koi = make_image(p, &img_item_koi, 170, 270, 140);

    for (int i = 0; i < 3; ++i) {
        lv_obj_t *ring = lv_obj_create(p);
        lv_obj_set_size(ring, 34 + i * 14, 10 + i * 4);
        lv_obj_set_style_bg_opa(ring, LV_OPA_TRANSP, 0);
        lv_obj_set_style_border_width(ring, 1, 0);
        lv_obj_set_style_border_color(ring, COL_GOLD_L, 0);
        lv_obj_set_style_radius(ring, LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_pad_all(ring, 0, 0);
        lv_obj_clear_flag(ring, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_flag(ring, LV_OBJ_FLAG_HIDDEN);
        s_app.wish_ripple[i] = ring;
    }

    s_app.wish_status = make_center_label(p, "心愿正在升空", &cn_font_12, COL_DEEP, 298);
    lv_obj_set_width(s_app.wish_status, 280);
    lv_obj_align(s_app.wish_status, LV_ALIGN_TOP_MID, 0, 298);
    lv_obj_set_style_bg_color(s_app.wish_status, COL_CREAM, 0);
    lv_obj_set_style_bg_opa(s_app.wish_status, LV_OPA_80, 0);
    lv_obj_set_style_radius(s_app.wish_status, 9, 0);
    lv_obj_set_style_pad_ver(s_app.wish_status, 3, 0);
    s_app.wish_done_btn = make_button(p, "收下福愿", 112, 318, 136, 28, true, cb_finish_wish, NULL);
    lv_obj_add_flag(s_app.wish_done_btn, LV_OBJ_FLAG_HIDDEN);
}

static void create_ui(void)
{
    s_app.scr = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(s_app.scr, COL_PALE, 0);
    lv_obj_set_style_bg_opa(s_app.scr, LV_OPA_COVER, 0);
    lv_obj_clear_flag(s_app.scr, LV_OBJ_FLAG_SCROLLABLE);

    s_app.bg = make_image(s_app.scr, &img_bg_ink, 0, 0, 256);
    lv_obj_move_background(s_app.bg);

    build_home();
    build_game();
    build_library();
    build_achievements();
    build_result();
    build_wish_choice();
    build_wish_anim();
    build_help();

    update_home();
    update_library();
    update_achievements();
    wish_select(WISH_DOUBLE);
    show_page(PAGE_HOME);
}

static void show_page(page_t page)
{
    s_app.page = page;
    for (int i = 0; i < PAGE_COUNT; ++i) {
        if (!s_app.pages[i]) continue;
        if ((page_t)i == page) lv_obj_clear_flag(s_app.pages[i], LV_OBJ_FLAG_HIDDEN);
        else lv_obj_add_flag(s_app.pages[i], LV_OBJ_FLAG_HIDDEN);
    }
    if (page == PAGE_LIBRARY) update_library();
    if (page == PAGE_ACHIEVE) update_achievements();
    if (page == PAGE_HOME) update_home();
    if (page == PAGE_PLAY) update_hud();
}

static void update_home(void)
{
    if (!s_app.home_coins) return;
    char buf[64];
    snprintf(buf, sizeof(buf), "%lu", (unsigned long)s_app.total_coins);
    lv_label_set_text(s_app.home_coins, buf);
}

static void update_library(void)
{
    int seen = 0;
    int visible = 0;
    for (int i = 0; i < CATALOG_COUNT; ++i) {
        bool has = is_seen((item_type_t)i);
        if (has) seen++;
        bool show = s_app.lib_filter == FILTER_ALL ||
                    (s_app.lib_filter == FILTER_COMMON && g_game_catalog[i].rarity == RARITY_COMMON) ||
                    (s_app.lib_filter == FILTER_RARE && g_game_catalog[i].rarity == RARITY_RARE) ||
                    (s_app.lib_filter == FILTER_HIDDEN && g_game_catalog[i].rarity == RARITY_HIDDEN);
        if (show) {
            int col = visible % 4;
            int row = visible / 4;
            lv_obj_set_pos(s_app.lib_card[i], 54 + col * 64, 90 + row * 47);
            lv_obj_clear_flag(s_app.lib_card[i], LV_OBJ_FLAG_HIDDEN);
            visible++;
        } else {
            lv_obj_add_flag(s_app.lib_card[i], LV_OBJ_FLAG_HIDDEN);
        }
        lv_obj_set_style_img_opa(s_app.lib_icon[i], has ? LV_OPA_COVER : LV_OPA_40, 0);
        lv_obj_set_style_border_color(s_app.lib_card[i],
            g_game_catalog[i].hidden ? COL_GOLD : (has ? COL_TEAL : lv_color_hex(0xB9C5B9)), 0);
        if (s_app.lib_badge[i]) {
            if (has) lv_obj_add_flag(s_app.lib_badge[i], LV_OBJ_FLAG_HIDDEN);
            else {
                lv_obj_clear_flag(s_app.lib_badge[i], LV_OBJ_FLAG_HIDDEN);
                lv_label_set_text(s_app.lib_badge[i], g_game_catalog[i].hidden ? "隐" : "新");
                lv_obj_set_style_bg_color(s_app.lib_badge[i], g_game_catalog[i].hidden ? COL_GOLD : COL_RED, 0);
            }
        }
    }
    for (int i = 0; i < 4; ++i) {
        bool active = ((int)s_app.lib_filter == i);
        lv_obj_set_style_border_width(s_app.lib_tab[i], active ? 2 : 1, 0);
        lv_obj_set_style_border_color(s_app.lib_tab[i], active ? COL_RED : COL_GOLD, 0);
        lv_obj_set_style_bg_opa(s_app.lib_tab[i], active ? LV_OPA_COVER : LV_OPA_70, 0);
    }
    char buf[64];
    snprintf(buf, sizeof(buf), "收集进度  %d/%d", seen, CATALOG_COUNT);
    lv_label_set_text(s_app.lib_progress, buf);
    lv_bar_set_value(s_app.lib_bar, seen, LV_ANIM_OFF);
}

static void update_achievements(void)
{
    bool state[6] = {
        s_app.wins >= 1,
        s_app.best_collected >= 3,
        s_app.best_collected >= ROUND_ITEM_COUNT,
        s_app.safe_rounds >= 1,
        s_app.koi_wish != 0,
        s_app.lantern_wish != 0,
    };
    int done = 0;
    for (int i = 0; i < 6; ++i) {
        if (state[i]) done++;
        lv_label_set_text(s_app.ach_states[i], state[i] ? "已达成" : "未达成");
        lv_obj_set_style_text_color(s_app.ach_states[i], state[i] ? COL_RED : COL_TEAL, 0);
        lv_obj_set_style_border_color(s_app.ach_cards[i], state[i] ? COL_GOLD : COL_PALE, 0);
    }
    char buf[64];
    snprintf(buf, sizeof(buf), "已达成 %d/6 · 接福 %lu 次", done, (unsigned long)s_app.wins);
    lv_label_set_text(s_app.ach_summary, buf);
}

static void update_result(bool success, fail_reason_t reason)
{
    if (s_app.result_banner_ok) {
        if (success) lv_obj_clear_flag(s_app.result_banner_ok, LV_OBJ_FLAG_HIDDEN);
        else lv_obj_add_flag(s_app.result_banner_ok, LV_OBJ_FLAG_HIDDEN);
    }
    if (s_app.result_banner_fail) {
        if (success) lv_obj_add_flag(s_app.result_banner_fail, LV_OBJ_FLAG_HIDDEN);
        else lv_obj_clear_flag(s_app.result_banner_fail, LV_OBJ_FLAG_HIDDEN);
    }
    char buf[96];
    int sec = (int)(s_app.round_elapsed_ms / 1000);
    int left = (ROUND_MS / 1000) - sec;
    if (left < 0) left = 0;
    if (success) {
        snprintf(buf, sizeof(buf), "接福达人 · 一次收集 %d 个福物", s_app.collected);
        lv_label_set_text(s_app.result_state, buf);
        lv_obj_add_flag(s_app.result_fail_reason, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(s_app.result_wish_btn, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(s_app.result_home_btn, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_label_set_text(s_app.result_state, fail_text(reason));
        lv_obj_add_flag(s_app.result_fail_reason, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(s_app.result_wish_btn, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(s_app.result_home_btn, LV_OBJ_FLAG_HIDDEN);
    }
    snprintf(buf, sizeof(buf), "本次收集  %d/%d", s_app.collected, ROUND_ITEM_COUNT);
    lv_label_set_text(s_app.result_collect, buf);
    snprintf(buf, sizeof(buf), "剩余时间  00:%02d", left);
    lv_label_set_text(s_app.result_time, buf);
    snprintf(buf, sizeof(buf), "连击数  x%d", s_app.max_combo);
    lv_label_set_text(s_app.result_combo, buf);
    snprintf(buf, sizeof(buf), "%lu", (unsigned long)s_app.total_coins);
    lv_label_set_text(s_app.result_score, buf);
    if (s_app.last_new_record) lv_obj_clear_flag(s_app.result_record, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(s_app.result_record, LV_OBJ_FLAG_HIDDEN);
    int coin_reward = s_app.round_coins / 3;
    if (coin_reward < 88) coin_reward = 88;
    int flower_reward = success ? 2 : 1;
    int scroll_reward = success ? 1 : 0;
    snprintf(buf, sizeof(buf), "x%d", coin_reward);
    lv_label_set_text(s_app.result_coin_reward, buf);
    snprintf(buf, sizeof(buf), "x%d", flower_reward);
    lv_label_set_text(s_app.result_flower_reward, buf);
    snprintf(buf, sizeof(buf), "x%d", scroll_reward);
    lv_label_set_text(s_app.result_scroll_reward, buf);
}

static void lightning_frame(int64_t now_us)
{
    if (s_app.page != PAGE_PLAY || s_app.round_state != ROUND_LIGHTNING) return;
    if (now_us / 1000 >= s_app.lightning_until_ms) finish_round(false, FAIL_LIGHTNING);
}

void ui_jie_fu_na_cai_start(void)
{
    if (!s_app.initialized) {
        if (!sdg_i18n_is_zh()) sdg_i18n_set(SDG_LANG_ZH);
        stats_load();
        create_ui();
        s_app.initialized = true;
        lv_scr_load(s_app.scr);
        sdgoods_app_shell_bind(s_app.scr);
        ESP_LOGI(TAG, "show");
    } else if (s_app.scr) {
        lv_scr_load(s_app.scr);
    }
    sdgoods_app_shell_set_exit_cb(on_menu_exit);
    sdgoods_app_shell_set_pause_cb(on_shell_pause);
    sdgoods_app_shell_set_resume_cb(on_shell_resume);
}

void ui_jie_fu_na_cai_poll(void)
{
    if (!s_app.initialized || !s_app.scr) return;
    int64_t now = esp_timer_get_time();
    if (s_app.page == PAGE_PLAY) {
        if (!sdgoods_app_shell_menu_is_open()) {
            game_frame(now);
            lightning_frame(now);
        }
    } else if (s_app.page == PAGE_WISH_ANIM) {
        wish_frame();
    } else if (s_app.page == PAGE_HOME) {
        if (s_app.home_group) {
            int bob = (int)(sinf((float)(now / 1000000.0) * 1.8f) * 3.0f);
            lv_obj_set_y(s_app.home_group, 112 + bob);
        }
        if (s_app.home_toast && s_app.home_toast_until > 0 &&
            now / 1000 > s_app.home_toast_until) {
            lv_obj_add_flag(s_app.home_toast, LV_OBJ_FLAG_HIDDEN);
            s_app.home_toast_until = 0;
        }
    }
}
