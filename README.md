<h1 align="center">拾巧 · Shiqiao</h1>

<p align="center"><strong>记得用途，就能找到。</strong> 用中文搜索 Codex、Antigravity 和 Claude Code 里装过的 Skill，按需更新，保留旧版。</p>

<p align="center">
  <a href="https://angery1.github.io/Shiqiao/"><strong>产品官网</strong></a>
  &nbsp; · &nbsp; <a href="https://github.com/angery1/Shiqiao/releases/latest/download/Shiqiao.exe"><strong>下载 Windows 版</strong></a>
  &nbsp; · &nbsp; <a href="https://angery1.github.io/Shiqiao/#video"><strong>观看 40 秒演示</strong></a>
  &nbsp; · &nbsp; <a href="https://angery1.github.io/Shiqiao/#try">在线体验</a>
  &nbsp; · &nbsp; <a href="docs/guide.md">使用指南</a>
  &nbsp; · &nbsp; <a href="https://github.com/angery1/Shiqiao/releases/tag/v1.3.0">v1.3.0 更新说明</a>
</p>

[![拾巧 40 秒产品演示。Skill 太多？用中文搜。点击在线播放，含配乐及中文字幕](docs/cover.webp)](https://angery1.github.io/Shiqiao/#video)

<p align="center">
  <a href="https://angery1.github.io/Shiqiao/#t=8">00:08 三款应用</a>
  &nbsp; · &nbsp; <a href="https://angery1.github.io/Shiqiao/#t=14">00:14 中文搜索</a>
  &nbsp; · &nbsp; <a href="https://angery1.github.io/Shiqiao/#t=24">00:24 分类与去重</a>
  &nbsp; · &nbsp; <a href="https://github.com/angery1/Shiqiao/releases/download/v1.2.1/Shiqiao-demo-1440p.mp4">下载 2K 原片</a>
</p>

## 哪些技能该更新了？

按 <kbd>Ctrl</kbd> + <kbd>U</kbd>，查看哪些技能有新版，哪些文件需要自己核对。比如只想升级论文分析和 PDF 转换，勾选这两项，点「更新所选」。其他技能保持原样。

<a href="https://angery1.github.io/Shiqiao/#updates">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="docs/updates-dark.png">
    <img src="docs/updates-light.png" alt="拾巧 v1.3.0 技能更新页示例。3 项有更新，已选择其中 2 项，右侧显示本机和上游版本" width="100%">
  </picture>
</a>

- **自动检查。** 启动时检查新关联或上次检查已过期的公开 GitHub 来源。默认由你确认安装。
- **按需自动更新。** 可以单独授权信任的来源。找不到原版、遇到文件冲突或本机修改时会跳过。
- **保留上个版本。** 更新前备份，用不惯可以回退。回退会取消该项的自动更新授权。

[试试勾选与回退](https://angery1.github.io/Shiqiao/#updates) · [查看支持范围与检查方法](docs/guide.md#技能更新) · [全部版本记录](https://github.com/angery1/Shiqiao/releases)

> 已安装旧版？保持「启动时自动更新拾巧」开启，联网打开拾巧，等更新完成后关闭再打开即可。也可以点左下角的下载箭头手动检查。软件自动更新与技能更新分别设置。

## 那个帮我读论文的 Skill，叫什么来着？

按 <kbd>Ctrl</kbd> + <kbd>K</kbd>，输入 **论文**。拾巧会找出匹配的技能，显示中文名、用途和来源。找到「研究论文分析」，按 <kbd>Enter</kbd>，就能复制原来的 `$workshop-fox` 指令。

<a href="https://angery1.github.io/Shiqiao/#t=14">
  <picture>
    <source media="(prefers-reduced-motion: reduce)" srcset="docs/chinese.png">
    <img src="docs/search.webp" alt="演示从输入论文、查看研究论文分析的中文简介，到复制 $workshop-fox 原始指令的过程" width="100%">
  </picture>
</a>

<sub>视频和截图使用演示数据。拾巧只整理本机已有的技能，下载包不包含这些示例。</sub>

## 开始使用

1. **下载后双击。** 把 [`Shiqiao.exe`](https://github.com/angery1/Shiqiao/releases/latest/download/Shiqiao.exe) 放在有写入权限的文件夹。Windows 10 / 11 x64，单文件免安装，v1.3.0 主程序 **860 KB**。
2. **选应用，搜用途。** 可以搜中文、英文原名、分类和备注。点开结果查看原文、复制指令或打开目录。常用的技能按 <kbd>Ctrl</kbd> + <kbd>D</kbd> 收藏。
3. **新装了技能？** 下次启动会自动扫描并标出变化。窗口开着时按 <kbd>F5</kbd> 刷新。自定义路径可以从左下角「目录」添加。

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/dark.png">
  <img src="docs/light.png" alt="拾巧的三栏界面，左边按应用和用途筛选，中间搜索技能，右边查看简介、来源和备注" width="100%">
</picture>

## 整理技能时，原文件会怎样？

**搜索、分类和去重不会改写技能文件。** 中文名、备注和分类都保存在拾巧里，复制时仍使用原始指令或名称。只有确认安装或授权自动更新时，拾巧才会备份并替换对应技能。

| 你遇到的情况 | 拾巧会怎么做 |
| --- | --- |
| 说明全是英文 | 根据名称和说明，在本机补上中文名、简介和分类。拿不准的会标「待核对」，可以查看原文再手动修改 |
| 同一技能在两个位置 | 同一应用中标识和内容一致的副本只显示一条，点「技能来源」切换位置。跨应用或内容有差异的同名技能分开显示 |
| 希望离线使用 | 搜索和中文整理都用本地数据，不调用模型，不上传技能内容。在「技能更新」中选择仅手动检查，再关闭左下角的拾巧软件自动更新，关闭窗口即退出 |

[找不到刚装的技能](docs/guide.md#找不到新装的技能) · [快捷键](docs/guide.md#快捷键) · [备份与迁移](docs/guide.md#备份迁移与卸载) · [反馈问题](https://github.com/angery1/Shiqiao/issues)

<details>
<summary><strong>软件更新与下载校验</strong></summary>

默认启动时会检查 GitHub Releases，有新版时校验签名、文件长度和 SHA-256，安装后下次打开生效。左下角下载箭头可手动检查或关闭自动更新。当前程序未使用 Windows Authenticode 证书签名。请从[发行页](https://github.com/angery1/Shiqiao/releases/latest)下载，按需查看 [校验方法](docs/releasing.md) 和 [网络与更新说明](docs/guide.md#网络与更新)。

</details>

<details>
<summary><strong>从源码构建</strong></summary>

项目使用 C++17、Win32、GDI+ 和静态链接的 zlib。构建工具链需提供 `zlib.h` 与 `libz.a`。在 Windows x64 上把 MinGW-w64 的 `g++` 和 `windres` 加入 PATH，在项目根目录打开 PowerShell。

```powershell
.\Build.ps1 -Probe
python -X utf8 .\tests.py -v
python -X utf8 .\tests_updates.py
```

构建会生成图标、资源和独立的 `Shiqiao.exe`。测试使用 Python 3 标准库和临时用户目录。直接运行 `probe.exe` 会显示本机技能名和路径。`--details` 可检查中文简介、分类及来源，`--find "会议任务清单"` 可检查匹配顺序。反馈问题前请去除个人信息。

[维护与版本校验](docs/releasing.md)

</details>
