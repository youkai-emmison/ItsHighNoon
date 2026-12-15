# It‘sHighNoon

UE 5.8.2 · Windows · C++ · 单人对战 AI 的卡牌桌游

当前里程碑为四时段环境预览和组牌逻辑。对战结算与 AI 待规则确认后接入。

## 运行预览

使用 UE 5.8 打开 `ItsHighNoon.uproject`。首次从源码打开时，允许引擎编译 C++ 模块。点击编辑器的「运行」，用数字键 1 至 4 或直接点击底部时段名称切换场景。按 Esc 退出编辑器内的预览。

## 检查规则

在编辑器的自动化测试面板中搜索 `ItsHighNoon.Rules`，运行 Deck 和 Phases，检查角色组牌、双方牌组独立性及四个回合的顺序。

[设计思路](Docs/01_设计思路.md)

## 引擎实机预览

| 黄昏 | 子午 |
| --- | --- |
| ![黄昏](Docs/Preview/Noon1.png) | ![子午](Docs/Preview/Noon2.png) |
| **黎明** | **午时已到** |
| ![黎明](Docs/Preview/Noon3.png) | ![午时已到](Docs/Preview/Noon4.png) |
