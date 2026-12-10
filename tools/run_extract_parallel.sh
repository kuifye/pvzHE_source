#!/bin/bash
# 并行启动 8 个僵尸提取分片（hash(base)%8 互不重叠）
cd /mnt/misc/pvzHE_psv
for i in 0 1 2 3 4 5 6 7; do
  nohup python3 tools/extract_all_zombies.py --of 8 --chunk $i > work/zombie_ext_$i.log 2>&1 &
done
sleep 2
echo "launched 8 extract chunks; alive=$(pgrep -f extract_all_zombies | wc -l)"
