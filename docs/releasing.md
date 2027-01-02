# 维护与版本校验

## 验证发行包

从同一版本的 GitHub Release 取下 `Shiqiao.exe` 和 `Shiqiao.update`。将它们放在与该版本 tag 对应的干净源码目录，用 Windows PowerShell 或 PowerShell 运行以下命令。构建本地版会覆盖同名程序，请先分开存放。

```powershell
g++ -std=c++17 -Os -s -static verify.cpp -o verify.exe -lbcrypt -lwinhttp
.\verify.exe
```

验证程序检查公钥签名、版本、文件长度、SHA-256 和篡改样本。它不执行待验的程序。清单的前四行按 ASCII 编码，每行末尾用 LF，依次为格式标志、三段式版本、十六进制 SHA-256、字节数。第五行为对前四行的 RSA-3072 / SHA-256 签名。

## 发布新版本

1. 统一修改 `update.h` 的版本宏、`app.rc` 的数字和字符串版本，以及 `app.manifest` 的版本字段。检查版本号单调递增。
2. 在干净目录执行 `Build.ps1 -Probe` 和 `python -X utf8 tests.py -v`，再运行 `python -X utf8 tests_updates.py`。用临时用户目录检查新建、修改、删除、收藏和重新打开。
3. 在持有对应 Windows 用户签名密钥的本机运行下方命令，替换示例版本号。签名脚本核对已有公钥与文件版本，拒绝不匹配的密钥。

```powershell
powershell.exe -NoProfile -File .\Sign.ps1 -Version 1.3.0
```

4. 按上节验证文件，把对应源码提交到主分支。创建指向该提交的草稿 Release，标签为 `v版本号`，附件必须包括原名 `Shiqiao.exe` 和 `Shiqiao.update`。确认附件与本地哈希一致后发布为最新稳定版。
5. 使用隔离的旧版测试副本检查实际下载、升级和备份，重新打开并核对新版哈希。不要重新打包或替换已签名的程序。
6. 检查 `https://github.com/angery1/Shiqiao/releases/latest/download/Shiqiao.update` 已指向新版本，再核对其指定的 `/releases/download/v版本号/Shiqiao.exe`。请保留这两个文件名和标签格式，旧版程序依赖这些地址。

## 密钥与分支

仓库只有公钥。现有客户端仅信任对应的签名者，签名私钥保存在发布者的 Windows 用户密钥容器内。不要把凭据、签名密钥、私人目录清单、真实技能配置或用户截图提交到仓库。迁移电脑或重装系统前应提前规划密钥轮换，在原密钥可用时发布信任新公钥的过渡版本。若原密钥无法使用，现有客户端需要用户手动获取并核验新版本。

自行分发修改版时，请在首次构建前将 `update.h` 中的仓库地址换为自己的地址并使用独立公钥，或关闭自己的更新通道。仅在新项目内初始化新的独立密钥容器。
