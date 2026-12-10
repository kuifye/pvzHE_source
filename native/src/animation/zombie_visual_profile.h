#ifndef ZOMBIE_VISUAL_PROFILE_H
#define ZOMBIE_VISUAL_PROFILE_H

/* 外观配置只描述变体的初始外观，不保存护甲血量或受伤状态。
 * 使用原始变体名作为稳定标识：多个变体可能共享同一个身体资源。
 * 此表目前尚未接入渲染；图层及验证状态见 docs/僵尸外观与图层.md。 */
typedef enum {
    ZOMBIE_HANDS_NORMAL,       /* 普通手部组合 */
    ZOMBIE_HANDS_FLAG,         /* 隐藏普通左手，使用摇旗手 */
    ZOMBIE_HANDS_SCREENDOOR,   /* 使用铁门专用手部组合 */
    ZOMBIE_HANDS_CUSTOM,       /* 角色自有手部，不套普通僵尸规则 */
    ZOMBIE_HANDS_UNVERIFIED    /* 尚未核实，不得据此推断具体图层 */
} ZombieHandProfile;

typedef enum {
    ZOMBIE_VISUAL_FROM_PACKET, /* 基础映射来自现有 td_packet 表，外观未逐项核实 */
    ZOMBIE_VISUAL_CURATED      /* 初始配置经人工整理；动态状态仍需核实 */
} ZombieVisualEvidence;

typedef struct {
    const char *variant_id;        /* 原始变体名；查找键，不能用共享文件夹替代 */
    const char *body_character;   /* 身体 Animate 资源名 */
    ZombieHandProfile hands;      /* 初始手部组合；不包含受伤后的动态状态 */
    const char *armor;            /* 初始护甲外观名称；NULL 表示无 */
    const char *overlay_character;/* 叠加 Animate 资源名；NULL 表示无 */
    const char *overlay_clip;     /* 叠加资源的片段名；无叠加时为 NULL */
    int show_mustache;            /* -1 未核实，0 关闭，1 显示 */
    const char *plant_character;  /* td_packet 植物头名称；NULL 不代表外观已核实 */
    int packet_kind;              /* td_packet 的 TD_PK_* 值；0 表示未知 */
    ZombieVisualEvidence evidence;/* 信息来源及核实程度，不是运行时可用性 */
} ZombieVisualProfile;

/* 指针指向静态只读配置；名称未知或为 NULL 时返回 NULL。 */
const ZombieVisualProfile *zombie_visual_profile_find(const char *variant_id);

#endif
