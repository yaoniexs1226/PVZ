# PVZ_Game

一个基于 C++20 + EasyX 的植物大战僵尸练习项目，当前版本已完成基础战斗循环、植物卡槽、波次系统、资源映射、音效管理与多轮视觉手感优化。

## 当前功能

- 5x6 草地区域的种植与铲除逻辑
- 植物卡槽、阳光消耗与冷却
- 植物/僵尸/子弹/阳光实体更新与碰撞
- 波次生成（普通、路障、铁桶僵尸）
- 向日葵产阳光 + 天降阳光（可收集吸附动画）
- 动画系统（`AnimationPlayer`）与受击反馈
- 音频系统（SFX/BGM、音量、静音、配置持久化）
- 资源清单映射层（`config/resource_manifest.cfg`）

## 技术栈

- C++20
- Visual Studio 2022 (v143)
- EasyX
- Windows 平台（Win32 API / MCI）

## 构建与运行

1. 使用 Visual Studio 2022 打开 `PVZ_Game.sln`
2. 选择 `Debug|x64`（或 `Release|x64`）
3. 直接生成并运行

也可以命令行编译：

```powershell
"C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe" PVZ_Game.sln /t:Build /p:Configuration=Debug /p:Platform=x64
```

## 目录说明

- `Game.cpp/.h`：主循环、输入、渲染、状态管理
- `Plant*.cpp/.h`：植物行为与动画
- `Zombie*.cpp/.h`：僵尸行为、受击与渲染
- `Managers.cpp/.h`：碰撞、阳光管理、波次管理
- `ResManager.cpp/.h`：图片资源加载与透明绘制
- `ResourceManifest.cpp/.h`：资源映射配置读取
- `AudioManager.cpp/.h`：音效与背景音乐管理
- `config/`：配置文件（音频、资源映射）
- `res/`：美术与音频资源
- `docs/`：优化计划与测试文档

## 说明

- 项目包含较多调参与手感优化代码，建议优先阅读 `GlobalConst.h`。
- 若替换素材文件名，优先通过 `config/resource_manifest.cfg` 做映射，避免直接改代码。
