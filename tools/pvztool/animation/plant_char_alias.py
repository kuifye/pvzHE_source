#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""植物角色名别名表。

移植版主表用**原作卡面名**（PlantLmitater / PlantWallnutBowling），而 pck 里
的资源目录名用**素材名**（Imitater / Wallnut）。烘焙脚本按角色名去 pck 找
`.res` / `.scn`，名字对不上就找不到，于是这两株会被判成 pending。

这里给出显式映射，烘焙时用它把「卡面名」翻译成「素材名」，
产出目录仍然用卡面名（运行时按卡面名索引）。
"""
# 卡面名（去掉 Plant 前缀） -> pck 里的素材名
CHARACTER_ALIAS = {
    # 模仿者：卡面叫 Lmitater（原作 UI 文案），素材目录叫 Imitater
    'Lmitater': 'Imitater',
    # 保龄球坚果：卡面叫 WallnutBowling，素材与 Wallnut 共用一套骨骼动画
    'WallnutBowling': 'Wallnut',
}


def resolve(name):
    """把卡面角色名翻译成 pck 素材名；无别名则原样返回。"""
    return CHARACTER_ALIAS.get(name, name)
