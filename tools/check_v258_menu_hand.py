#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v258 自检已并入 tools/check_v259_menu_hand.py（本文件只做转发）。

v258 当时钉的是「HAND_SCALE=1.20f、手画在前景 s_front 之前」。
v259 按维护者反馈把层次收回（手盖住商店/书/水壶，只有草叶压手根），
并把素材重烘焙成手/泥土两层、缩放改为 1.38 / 0.90 —— v258 的断言
已全部过期，留着只会变成一堆假红项。

保留这个文件名是为了让 V258 开发日志里的引用不断链；跑它会直接执行
当前的 v259 自检，结果就是菜单僵尸手的当前状态。
"""
import os
import runpy

runpy.run_path(
    os.path.join(os.path.dirname(os.path.abspath(__file__)),
                 'check_v259_menu_hand.py'),
    run_name='__main__')
