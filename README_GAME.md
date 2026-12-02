# LuckVault · 接福纳财 · SDG02 ESP32-S3 国风接物小游戏

基于谷仓官方开源 BSP（`SDGOODS/SDGOODS-ESP32S3`）派生的单应用固件。设备为 **360×360 圆屏、CST816 触摸、ESP32-S3-R8 + 8MB PSRAM**。

- GitHub 备份：<https://github.com/liguanglin622/Paddy-Luck-Vault>
- 谷仓开放平台：已上架 · <https://sdgoods.ai/market.html?id=cmx68tpeo00ohmu01i3emn1dk>
- GitHub Release：<https://github.com/liguanglin622/Paddy-Luck-Vault/releases/tag/v1.0.0>
- 固件 ID：`cmx68tpeo00ohmu01i3emn1dk`

![九屏真机预览](preview/preview-final.png)

## 已实现玩法

- **全屏任意位置左右滑动**控制少女与托盘；不再限制滑动高度，托盘可以滑到屏幕左右边缘之外一半，边角掉落物也能接。
- 托盘尺寸缩至 **180 px 宽**，接取判定半宽 **62 px**；乌云缩至 **64×42 px**，落雷判定同步收紧。
- 每轮严格掉落 **3 类可收集物**：图鉴中随机 2 类 + 锦鲤/孔明灯中随机 1 类。
- 每类 2 个，共 **6 件**；接住后永久堆进托盘，托盘最多容纳 6 件。
- 60 秒内集齐 6 件即成功；漏接计数按附件显示为 `0/3`，达到 3 次、时间耗尽或托盘溢出均失败。
- **乌云每轮必出现**。乌云撞到托盘会触发金雷闪屏，并立即挑战失败。
- 结算页显示本次收集 6/6、剩余时间、连击数、新纪录与奖励；成功后进入“成就达成”页择愿：
  - 双倍元宝：下一轮结算元宝 ×2
  - 增加分数：下一轮结算分数 +50%
  - 再玩 2 次：追加两次开运机会
- 许愿动画：角色在荷塘边放出孔明灯，灯火升空；锦鲤游入鱼塘并荡开水纹，随后发放福愿。
- 图鉴、成就、元宝、锦鲤/灯愿进度均写入 NVS，断电保留。

## 托盘与滑动

| 托盘滑到左边缘 | 托盘滑到右边缘 |
|---|---|
| ![左边缘](preview/final/game_left.jpg) | ![右边缘](preview/final/game_right.jpg) |

- 托盘宽 **180 px**，接取判定半宽 **62 px**；中心可移动到 `x=0` 或 `x=360`，因此左右边角掉落物都能接。
- 触摸控制区为**整块屏幕**，不再限制在屏幕下方 68–320 px。
- 乌云缩小为 **64×42 px**，落雷判定同步收紧。

## 图鉴

常规 15 件：铜钱、葫芦、寿桃、石榴、璎珞、中国结、玉佩、毛笔、古琴、箫、笛、香囊、兔子花灯、金元宝、玉如意。

隐藏 2 件：锦鲤、孔明灯。图鉴总数为 **17/17**，并支持“全部 / 常规 / 珍稀 / 隐藏”筛选。

## 视觉资源

按照用户提供的国风参考稿重制：淡彩宣纸底、青绿远山、朱砂与鎏金描边、Q 版国风少女、荷塘与孔明灯。

- 参考抠图：`assets/ref_cut/*.png`（角色、福物、灯笼、莲花等）
- 参考分镜：`assets/ref_src/*.png`（背景重组用的原始分镜）
- 位图成品：`assets/png/*.png`
- 重组/调色/字号缩放：`python3 tools/compose_art.py`
- 打包为 LVGL RGB565(A)：`python3 tools/pack_assets.py`
- LVGL 图像数组：`main/assets/game_assets.c`

> 旧版 `tools/gen_game_assets.py` 为第一版纯 SVG 素材管线，已被 `compose_art.py + pack_assets.py` 取代。

## 目录

```text
main/apps/ui_jie_fu_na_cai.c   首页/游戏/暂停/结算/图鉴/许愿与状态机
main/apps/game_catalog.c       17 件图鉴、分类与每轮抽取
main/assets/game_assets.c      LVGL 图像数组（高字节在前，适配 LV_COLOR_16_SWAP=1）
preview/preview-final.png      九屏真机截图
preview/final/*.jpg            单屏真机截图
tools/compose_art.py           素材重排与最终 PNG
tools/pack_assets.py           PNG → LVGL C 数组
tools/build_game.sh            本机 ESP-IDF 环境封装
```

## 编译

```bash
./tools/build_game.sh build
```

产物：

```text
build_jie_fu_na_cai/JIE_FU_NA_CAI.bin
dist/JIE_FU_NA_CAI_app.bin        # 通过 tools/pack_app.py 校验后的应用包
```

当前构建结果（2026-12-02）：

- 固件大小：`2,992,640` 字节（2.85 MB）
- 3 MB 槽位占用：约 95%；平台 2.9 MB 保守上限的 98%
- 目标：ESP32-S3，应用包校验通过
- SHA-256：`b5bd6808d5aa2caa595da82104cec0b8e1c10b5ede3856930b29c8ca43d37fc1`

## 烧录

```bash
PORT=/dev/cu.usbmodemXXXX ./tools/build_game.sh flash
```

首次空片或救砖才需要烧引导层；正常设备只安装应用槽，请使用
`dist/JIE_FU_NA_CAI_app.bin`（不带地址的纯应用镜像）。

## 操作

- 屏幕**任意位置**（含顶部/底部）左右滑动即可控制人物与托盘；托盘可滑到屏幕外一半以接边缘掉落。
- 右上暂停按钮可暂停、重开或返回首页。
- 屏幕顶部下滑打开 BSP 自带控制中心（音量、亮度、电量、退出）。
- 控制中心打开时游戏自动暂停，关闭后继续。

## 说明

- 本工程保留官方 Apache-2.0 版权与 NOTICE 声明。
- 标题字体为 Ma Shan Zheng（SIL OFL 1.1），正文为 Noto Sans SC（SIL OFL 1.1）。
- 角色、福物与场景按用户提供的参考稿重制；参考图版权归用户/原权利人所有，仅用于本项目的二次开发。
