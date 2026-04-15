# 第三轮重构/优化/修复计划（视觉、动画、种植区域）

## 本轮目标问题

1. 点击植物后拖动到场上种植时，整块网格被染黑；目标为“植物虚影图 + 降低透明度/亮度”，而不是纯黑方块。  
2. 植物和僵尸动画丢失（当前表现近似静态）。  
3. 种植区域需要覆盖完整草地的五行（不是只覆盖上半区域）。  
4. 僵尸受击时出现白色方块；目标为“僵尸本体短时提亮，再平滑恢复”。

---

## 根因分析

## P1 虚影变黑块

- 当前实现是“先画图，再叠加黑色矩形遮罩”，且遮罩范围按格子矩形，导致整格变黑。  
- 缺少基于实体贴图的“局部透明叠加”策略。

## P2 动画丢失

- 二轮中把若干动画切到单帧资源（或同资源重复），导致帧切换不可见。  
- 资源清单映射未区分 walk/attack 的不同动画帧源（尤其僵尸）。  
- 对 GIF 动画和状态切换缺少“稳定回退策略”。

## P3 五行草地未铺满

- `GRID_ROW_COUNT` 为 5 但 `LAWN_OFFSET_Y` 与 `CELL_SIZE` 的组合未覆盖草地区域高度。  
- 网格起点与背景中草地 top/bottom 像素边界未对齐。

## P4 僵尸受击白块

- 受击反馈采用矩形覆盖（按包围框实心填充），导致“方块白闪”。  
- 缺少基于僵尸图像本体的亮度参数插值（hit flash intensity）。

---

## 执行方案（按顺序）

## 阶段 A：虚影绘制修复（P1）

### A1 虚影策略改造
- 取消“黑色整格矩形遮罩”。
- 改为：
  1) 使用植物对应贴图（优先动画首帧或静态卡图）绘制。  
  2) 叠加低强度白/灰透明层，仅覆盖植物图像包围框（非整格）。  

### A2 透明预览参数
- 新增常量：
  - `GHOST_ALPHA`（建议 90~140）
  - `GHOST_BRIGHTNESS_SCALE`（建议 0.65~0.8）

### A 验收
- 拖拽预览时能看到“暗化植物图”，且不再出现整格黑块。

---

## 阶段 B：动画恢复与稳定化（P2）

### B1 植物动画恢复
- 恢复 `Peashooter/Sunflower/SnowPea/Wallnut` 的多帧状态策略：
  - idle / attack 至少两段资源区分（允许清单映射覆盖）。
- 对缺资源项保留 fallback，但不回退成单帧常驻。

### B2 僵尸动画恢复
- 强制区分：
  - `RES_ZOMBIE_*`（walk）
  - `RES_ZOMBIE_*_ATTACK`（eat）
- `resource_manifest` 为 walk/eat 分开映射，不允许同键同文件。

### B3 动画回归保护
- 若映射资源不存在，回退到默认英文路径并打印一次告警日志（避免静默丢动画）。

### B 验收
- 植物 idle 有动态变化；开火时可见状态切换。  
- 僵尸 walk 与 eat 动画明显不同，切换自然。

---

## 阶段 C：五行草地对齐（P3）

### C1 草地边界校准
- 以当前背景图实际草地区域测定：
  - `LAWN_TOP_PIXEL`
  - `LAWN_BOTTOM_PIXEL`
- 用 5 行重新反推 `CELL_SIZE` 或 `LAWN_OFFSET_Y`（优先调 offset，减少牵连）。

### C2 网格与点击统一
- 同步更新：
  - 点击坐标转 row/col
  - 植物虚影 row/col
  - 网格线绘制范围
  - 僵尸/植物行中心坐标计算（必要时）

### C 验收
- 五行网格完整覆盖草地高度，无明显草地空置带。  
- 所有可见草地区域（不含房屋列/马路列）都可种植。

---

## 阶段 D：僵尸受击亮度插值（P4）

### D1 去除白块覆盖
- 移除僵尸受击时的实心矩形白块绘制。

### D2 改为亮度动画
- 在僵尸类增加：
  - `hitBrightness`（当前亮度系数）
  - `hitBrightnessVelocity` 或定时插值参数
- 命中时设置亮度瞬时抬高（例如 1.25），随后在 0.08~0.15s 回落到 1.0。

### D3 渲染实现方式
- 方案优先级：
  1) 图像局部高亮叠加（基于实体包围框边缘淡白）  
  2) 若引擎限制明显，则用细描边 + 小幅偏亮替代，不再实心填充。  

### D 验收
- 命中时僵尸本体“微亮一下”后恢复。  
- 不再出现“所在方块白块”。

---

## 关键改动文件（预期）

- `Game.cpp`（虚影绘制、点击换算、网格范围）
- `GlobalConst.h`（虚影参数、草地对齐参数）
- `Plant.cpp`（植物动画状态恢复）
- `Zombie.cpp` / `Zombie.h`（受击亮度插值、去掉白块）
- `config/resource_manifest.cfg`（walk/eat 分离映射）
- （可选）`ResManager.cpp`（资源回退告警）

---

## 回归测试清单（本轮）

1. 选中植物移动鼠标：虚影为“暗化植物图”，无黑块。  
2. 豌豆/向日葵/寒冰射手：idle 与行为动画可见。  
3. 僵尸靠近植物：walk -> eat 动画切换可见。  
4. 五行草地覆盖：上到下都可种植（左右列仍不可种）。  
5. 子弹命中僵尸：本体亮度短时增加后恢复，无白方块。  

---

## 提交拆分建议

- Commit 1：`fix(preview): replace black tile ghost with dimmed plant preview`
- Commit 2：`fix(animation): restore plant/zombie state animations with manifest-safe mapping`
- Commit 3：`fix(grid): realign five-row plantable area to full lawn`
- Commit 4：`fix(hitfx): replace zombie white tile flash with brightness interpolation`

