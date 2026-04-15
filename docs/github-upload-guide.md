# GitHub 提交流程与内容建议

本文用于指导当前 `PVZ_Game` 项目上传到 GitHub 时应该提交哪些内容、哪些内容不建议提交，以及推荐的首次仓库说明结构。

## 一、建议提交的内容（应该提交）

### 1) 源代码与工程文件

- `*.cpp`
- `*.h`
- `PVZ_Game.sln`
- `PVZ_Game.vcxproj`

> 注：`*.vcxproj.filters` 当前被 `.gitignore` 忽略，可选。若希望仓库内也保留 VS 文件分组，可从 `.gitignore` 中移除该项后再提交。

### 2) 运行所需配置与文档

- `config/audio_settings.cfg`
- `config/resource_manifest.cfg`
- `docs/*.md`
- `README.md`

### 3) 运行所需资源

- `res/` 下实际被游戏使用的图片与音频资源
- `res/audio/` 下 SFX/BGM 资源（若已配齐）

## 二、不建议提交的内容（不要提交）

这些属于编译产物或本地缓存，应保持忽略：

- `.vs/`
- `x64/`, `Debug/`, `Release/`
- `PVZ_Game/x64/`
- `*.obj`, `*.pdb`, `*.idb`, `*.ilk`, `*.tlog`
- `*.log`, `Thumbs.db`, `.DS_Store`
- `*.vcxproj.user`

当前仓库的 `.gitignore` 已覆盖以上主要项，建议继续保留。

## 三、当前项目推荐提交范围

结合你当前工程状态，建议采用如下策略：

### 方案 A（推荐，首发更干净）

- 提交完整代码、配置、文档
- 只提交当前游戏逻辑实际引用到的核心资源（英文命名主资源 + `res/audio/`）
- 其余扩展中文资源先不提交，后续按“素材包”分支再整理

优点：仓库体积可控、结构清晰、首次浏览体验好。

### 方案 B（完整素材库）

- 将 `res/` 全量提交（含所有中文素材）

优点：资源齐全；缺点：仓库会明显变大，后续 clone 较慢。

## 四、首次提交建议说明（可用于 Release/仓库简介）

- 项目类型：C++ EasyX PVZ 练习项目
- 当前状态：可编译运行，完成基础玩法闭环和多轮视觉手感优化
- 已实现：动画系统、碰撞系统、阳光与卡槽系统、波次系统、音频系统、资源映射层
- 后续方向：更多植物/僵尸类型、关卡与UI完善、资源管理规范化

## 五、建议的提交步骤（PowerShell）

> 下面命令是“推荐范式”，你可按实际选择资源范围。

```powershell
# 1) 查看状态
git status

# 2) 先提交代码/配置/文档
git add *.sln *.vcxproj *.cpp *.h config docs README.md .gitignore

# 3) 再按策略提交资源（示例：先提交主资源）
git add res/audio
git add res/Background.jpg res/Sun.gif res/Card.png res/Shovel.png
git add res/Peashooter.gif res/Peashooter.png res/SunFlower.gif res/SunFlower.png
git add res/WallNut.gif res/WallNut.png res/WallNut1.gif res/WallNut2.gif
git add res/SnowPea.gif res/SnowPea.png res/ZombieWalk1.gif res/ZombieWalk2.gif
git add res/ZombieAttack.gif res/ConeZombieWalk.gif res/ConeZombieAttack.gif
git add res/BucketZombieWalk.gif res/BucketZombieAttack.gif

# 4) 提交
git commit -m "feat: initial open-source snapshot of PVZ_Game"

# 5) 关联远程并推送（首次）
git remote add origin <your-github-repo-url>
git branch -M main
git push -u origin main
```

## 六、上传前检查清单

- [ ] 本地 `Debug|x64` 编译通过
- [ ] 游戏可正常进入并进行基础对战
- [ ] 配置文件已包含（`config/`）
- [ ] 无构建垃圾文件进入暂存区
- [ ] `README.md` 能清楚说明项目现状

