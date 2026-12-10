/* 自动生成，勿手改 —— 由 tools/extract_challenge_thumbs.py 从 pck 生成
 * 用途：挑战页(tab=3)每张卡片的缩略图在图集里的位置。
 * -1 表示该关卡在 pck 里没有配图（杂交公园三关就是这种情况）。
 */
#ifndef TD_CHALLENGE_THUMBS_H
#define TD_CHALLENGE_THUMBS_H

#define CHALLENGE_THUMB_W    80
#define CHALLENGE_THUMB_H    65
#define CHALLENGE_THUMB_COLS 12
#define CHALLENGE_LEVEL_COUNT 147

/* 与 MODE_TABS[3].levels 同序 */
static const short CHALLENGE_LEVEL_THUMB[CHALLENGE_LEVEL_COUNT] = {
       0,   1,   2,   3,   4,   5,   6,   6,   7,   7,   8,   8,   9,   9,  10,  10,  11,  11,
      12,  13,  14,  15,  16,  17,  18,  19,  20,  21,  22,  23,  24,  25,  26,  27,  28,  29,
      30,  31,  32,  33,  34,  35,  36,  37,  38,  30,  31,  32,  39,  40,  41,  42,  43,  44,
      45,  46,  47,  48,  49,  50,  51,  52,  53,  54,  55,  56,  57,  58,  59,  60,  61,  62,
      63,  64,  65,  66,  67,  68,  69,  70,  71,  72,  73,  74,  75,  76,  77,  78,  79,  80,
      81,  82,  83,  84,  85,  86,  87,  88,  89,  90,  91,  92,  93,  94,  95,  96,  97,  98,
      93,  94,  95,  96,  97,  98,  99, 100, 101, 102, 103, 104, 105, 106, 107, 108, 109, 110,
     111, 112, 113, 114, 115, 116, 117, 118, 119, 120, 121, 122, 123, 124, 125, 126, 127, 128,
      -1,  -1,  -1,
};

#endif /* TD_CHALLENGE_THUMBS_H */
