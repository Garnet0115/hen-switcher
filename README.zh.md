# hen-switcher

[English](README.md) | [日本語](README.md#日本語) | **中文** | [한국어](README.ko.md) | [Español](README.es.md)

> 本文档为机器翻译，如有出入，以英文版和日文版为准。

一款在 Switch 2（kaiHEN 环境）中一键切换 kaiHEN / SeanHeuc 分支 / okaihen / nx2-flow 改版 HEN 配置文件的工具。插件管理和 HEN 下载（保存为配置文件）也可以完全在工具内完成。
作者：Muse feat.Garnet

*Switch 2（23.0.1，Civ7 autoloader）上 kaiHEN / okaihen / nx2-flow 改版 HEN 的配置文件切换器 + 插件管理器。快照当前 `/kaihen` 集合，通过哈希验证和重命名交换在已保存的配置文件之间切换，开关插件，并可从 GitHub 下载 HEN 构建保存为配置文件——绝不触碰当前集合。*

> **警告**：v0.1.x 是原型。切换和恢复受哈希验证与回滚保护，但实机测试仍不充分。请务必先快照当前可用的环境，并理解下方的 PC 恢复步骤后再使用。使用风险自负。

## 功能

- **配置文件列表与切换**：一键切换到已保存的配置文件。切换方式为「复制到暂存区 → 哈希验证 → 重命名交换」，之前的环境保留为 `/kaihen.prev-<timestamp>`（以及 `/hbmenu.prev-<timestamp>.nro`）。切换后重启并通过 Civ7 Load Game 重新进入，或在支持的 HEN 上通过重载（见下）直接生效（仅切换不会改变当前运行的 HEN）
- **列表滚动与派系配色**（v0.1.6）：即使配置文件多到一屏放不下，也可用方向键上下（支持长按重复）和摇杆上下滚动选择。右边缘有滚动条，右上角有「3/12」之类的位置指示。插件列表、prev 备份列表、插件保存位置选择同样如此。配置文件按派系配色分组（官方 kaiHEN=蓝色、okaihen=橙色、SeanHeuc 分支=紫色、nx2-flow 改版=绿色、其他=灰色）。可通过每行左边缘的色条和右侧小标签区分，排序为官方 → okaihen → SeanHeuc → nx2-flow → 其他。下载界面和保存槽位选择使用相同配色。与当前环境一致的配置文件带有通常的「与当前相同」徽章，打开列表时该行已被选中
- **必须快照**：当前环境与任何配置文件都不一致时，不能切换也不能恢复 prev。这是为了防止丢失重要环境。开关插件也会破坏一致性，切换前请重新快照
- **插件设置**：列出当前 `/kaihen/plugins/`（扁平形式 `*.nso` 和文件夹形式 `<name>/<name>.nso` 两者）和 `plugins-disabled/`，按 A 通过移动开关启用/禁用。更改从下次启动起生效。未知插件或残留插件可能阻止启动（可能是 autoloader 卡住的原因）。在配置文件列表按 X 可只读查看该配置文件内的插件
- **下载 HEN**：从 GitHub 获取并保存为配置文件（不触碰当前 `/kaihen`）。下载到 `*-dl` 配置文件，因此绝不会覆盖或挤掉快照槽位（`okaihen` / `official` / `nx2flow`）
  - 官方 kaiHEN 20261201.1：ouncebrew/kaihen 日期版的完整集合 → `official-dl`（固定为此版本）
  - 官方 kaiHEN 1.0.0：ouncebrew/kaihen 1.0.0 的完整集合 → `official100-dl`（与 `official-dl` 分开的选项）※ **警告**：据 1.0.0 发布说明，大多数 autoloader 需要更新，可能无法通过 Civ VII 或 Minecraft Bedrock 启动（官方仅支持 SmileBASIC 4）。下载只是保存配置文件，但切换风险自负。尝试前务必保留一个可用的配置文件。不含 hpak / OunceShell（配置文件只有 `kaihen/` + `hbmenu.nro`）
  - SeanHeuc kaiHEN 分支：SeanHeuc/kaihen 的完整集合 → `seanheuc-dl`。这是整合了上游 main 未发布更改的先行分支（插件文件夹形式、按住 R 启动时的冻结修复、Switch 1 / Switch 2 Edition 的 R 启动修复等）。它也是 nx2-flow 改版 HEN 配置文件的基础。※ 不含 OunceShell（配置文件只有 `kaihen/` + `hbmenu.nro`）
  - okaihen：在官方 20261201.1 基础上叠加 okaihen（hen/ro/attach/bootstrap）的集合 → `okaihen-dl`（基础固定为日期版，而非 1.0.0）※ 不含 nupvfs 等插件。需要的插件请从已保存环境手动复制
  - nx2-flow 改版 HEN：在 SeanHeuc/kaihen 基础上叠加 nx2-flow 改版 hen/ro 的集合 → `nx2flow-dl`（因为该分支的 README 要求 SeanHeuc 版基础）
  - 若已有同名 `*-dl` 配置文件，旧的会先移到 `profiles/<id>.old-<timestamp>` 再保存（不会删除）
- **下载插件**：从 GitHub 获取单个插件并放入所选配置文件（默认为已保存的配置文件。也可以直接放入当前环境，但那样切换前需要重新快照）。同名插件会把旧的移开。按目标配置文件的形式（扁平／文件夹）放置，并验证和记录 NSO magic 与哈希
  - ftpd：NerdsMcGee/kaihen-ftpd-plugin（FTP 服务器）
  - ouncerpc：WeWaffles/ouncerpc（Discord Rich Presence。另需 PC 端 companion）
  - kai-menu-music：WeWaffles/kai-menu-music（菜单音乐。另需 selector 和 WAV）
  - seedswap-sig：无单独分发。SeedSwap 首次添加到 HOME 时自行放置（按手动放置处理）
  - nupvfs：无单独分发。请保管好现有的 `nupvfs.nso`
  - Ultrahand / libinject：内置于 okaihen。无单独分发
- **kaiHEN 重载**（v0.1.7，Issue #3）：在支持热重载的 HEN（官方 kaiHEN 1.0.0 及以后，以及其派系分支）上，可无需重启就切换到 SD 卡上的 `/kaihen`（hen/ro）并重启插件。也可在切换完成界面选择。支持与否在启动时向 HEN 查询判定，不支持时（如日期版 20261201.1）会显示原因且不执行。重载完成后本应用关闭到 HOME Menu（不返回 hbmenu）。失败时当前 HEN 继续运行
- **删除与保留上限**（v0.1.7，Issue #4）：在配置文件列表和 prev 列表中按 − 按钮删除（有确认界面）。与当前环境相同的配置文件和最新的 prev 备份不能删除。在主菜单切换「旧副本保留上限」无限制／3／5／10，会按 HEN 派系、由新到旧保留 prev 备份和被移开的旧配置文件（`<id>.old-<timestamp>`）至上限，自动删除更旧的（v0.1.8 改为按派系。例如上限 3 时官方 3、SeanHeuc 3、okaihen 3 各自保留。与当前环境相同的副本和最新 prev 始终排除）。默认无限制，不自动删除任何东西。设置保存在 `config.txt` 的 `snapshot_cap=`
- **文件管理器**（v0.1.8）：浏览 SD 卡，重命名、复制、移动、删除、新建文件夹（A：打开文件夹，X：操作，Y：新建文件夹，B：上一级）。文件夹在前、按名称排序，显示大小、日期和可用空间。复制／移动通过选择目标文件夹，覆盖必定确认，复制前检查可用空间。当前环境（`/kaihen`、`/hbmenu.nro`）和本工具文件夹（`/switch/hen-switcher`）受保护，保护启用（默认）时不能删除、移动、重命名。可在主菜单「文件管理器保护」中禁用，但即使如此每次操作前都会出现显示目标路径的强确认（设置是 `config.txt` 的 `filer_protect=on/off`）。`/switch` 下和 prev 备份等与其他自制应用或恢复相关的位置始终警告
- **长行横向滚动**（v0.1.9）：列表中选中行的文字放不下时，等待约 0.8 秒后横向滚动显示末尾，稍停后返回，循环往复（标题行和下方说明行两者）。未选中的行照旧以「…」省略显示。适用于配置文件名、插件名、文件管理器的文件名、下载条目、prev 备份、插件下载／保存位置选择、主菜单等。文字不会滑到派系色条／标签或状态徽章下面
- **prev 备份**：从 `/kaihen.prev-*` 列表回到之前的环境（当前环境会被移开成为新的 prev）
- **语言**：日语 / English 切换（保存在 `/switch/hen-switcher/config.txt`）
- 操作：方向键上下（长按连续滚动）或摇杆上下选择，A 确认，B 返回，+ 退出。也支持触摸选择

## 安装

1. 从发布中下载 `hen-switcher.nro`，复制到 SD 卡的 `/switch/hen-switcher/hen-switcher.nro`
2. 启动 kaiHEN，从 hbmenu 打开 HEN Switcher

## 首先要做的事（重要）

1. 启动时会显示当前环境（是否像 okaihen）和「是否已保存」
2. **首先用「保存当前环境」把当前环境保存到槽位（例：`okaihen`）。** 当前 `/kaihen` + `hbmenu.nro` 会整套复制到 `/switch/hen-switcher/profiles/okaihen/`，逐文件哈希（FNV-1a 64）记录在 `profile.txt`
3. 保存完成前不能切换和恢复 prev（见上方「功能」）

## 前提（网络连接）

仅在使用下载功能时需要网络连接。将主机连接 Wi-Fi 前，请设置 90DNS。

- 首选 DNS：`163.172.141.219`
- 备用 DNS：`207.246.121.77`（亚洲／大洋洲）
- 禁用 IPv6，或在两个 IPv6 DNS 字段都填 `::` 将其堵住

连接目标只有 github.com / api.github.com 和 GitHub 的 CDN。仅在打开下载界面时初始化网络（socket/SSL）。但将主机连网本身的风险（更新／封禁）依然存在。风险自负。

## SD 卡上的布局

```
/kaihen/                              current environment (read by the autoloader)
/hbmenu.nro                           current hbmenu
/kaihen.prev-YYYYMMDD-HHMMSS/         environment just before switching (older ones auto-deleted only when a cap is set)
/hbmenu.prev-YYYYMMDD-HHMMSS.nro      hbmenu just before switching
/switch/hen-switcher/hen-switcher.nro this tool
/switch/hen-switcher/config.txt       language / retention cap / file-manager protection settings
/switch/hen-switcher/hen-switcher.log log (check this if something fails)
/switch/hen-switcher/profiles/<id>/   profile (kaihen/ + hbmenu.nro + profile.txt)
/kaihen/plugins/                      enabled plugins
/kaihen/plugins-disabled/             disabled plugins
```

手动创建配置文件时，只需在 `profiles/<任意名称>/` 内放置 `kaihen/` 文件夹和 `hbmenu.nro` 就会出现在列表中（若无 `profile.txt`，启动时计算哈希）。必需文件是 `kaihen/bootstrap.bin`、`kaihen/bin/hen/main`、`kaihen/bin/ro/main`、`kaihen/bin/game/main`。

## 安全设计

- 切换、保存、下载的写入目标仅限 `/switch/hen-switcher/` 下，以及 `/kaihen` 与 `/hbmenu.nro` 的重命名交换
- 删除范围严格限定。手动删除（− 按钮，有确认）仅限 `profiles/` 直属的配置文件和 `kaihen.prev-<timestamp>`，拒绝与当前环境相同的配置文件和最新 prev。保留上限（默认：无限制，按派系）的自动删除也仅以旧 prev 和被移开的旧配置文件为对象
- 文件管理器仅处理 SD 卡内（`sdmc:/`）。当前环境和本工具文件夹受保护，保护启用时拒绝删除、移动、重命名。即使禁用保护，每次都会出现强确认。覆盖也必定确认
- 切换前进行可用空间检查和暂存集合的哈希验证，失败则不切换
- 重命名中途失败时按逆序回滚。切换后再次验证哈希
- 下载仅保存配置文件，不写入当前环境。拒绝危险的 zip 路径（绝对路径、`..`）
- 下载目标隔离在 `*-dl` 配置文件，绝不覆盖快照槽位

## PC 恢复步骤

切换后无法启动时，将 SD 卡插入 PC：

1. 把 `/kaihen` 重命名为 `/kaihen.bad` 之类（不要删除）
2. 把最近的 `/kaihen.prev-<timestamp>` 重命名为 `/kaihen`
3. 若也要恢复 hbmenu，把 `/hbmenu.nro` 移开，将 `/hbmenu.prev-<timestamp>.nro` 重命名为 `/hbmenu.nro`
4. 放回主机重启，通过 Civ7 Load Game 进入

从已保存配置文件恢复时，将 `profiles/<id>/kaihen` 复制（或重命名）为 `/kaihen`。

## 注意事项

- 这是 v0.1.x 原型。仍有未在实机验证的项目
- 可下载的 okaihen 是与官方 20261201.1 基础的组合，版本兼容性未验证。务必先保存当前可用环境
- 官方 kaiHEN 1.0.0（`official100-dl`）不保证能用 Civ VII autoloader 启动（见上方警告）。切换前请准备可用的配置文件和 PC 恢复步骤

## 构建

需要 devkitPro + ounce-devkit（面向 Switch 2）。

```sh
export DEVKITPRO=/opt/devkitpro
make
```

开发时使用的配置：

- devkitA64 r29.2、switch-tools、switch-zlib（附带 minizip）
- libounce 20261127 / libkaihen 20261201.1（ouncebrew 官方包）

图标（`icon.jpg`）是二进制文件，不包含在仓库中。构建前请重新生成（若缺失，将使用 libnx 默认图标构建）：

```sh
python3 tools/make_icon.py
```

字体是 Noto Sans CJK JP（OFL，见 `tools/licenses/`），以 UI 使用的尺寸（26/30/34/38/44/48px）精确烘焙的预生成头文件（`source/font_noto*.h`）包含在仓库中。字符串／字形一致性检查：

```sh
python3 tools/check_strings.py
```

主机端测试（哈希、清单、安全判定等）：

```sh
cd tests && cc -I../source -o host_test host_test.c && ./host_test
```

## 历史

v0.1.0 是首个版本（最新是 v0.1.9）。见 [CHANGELOG.md](CHANGELOG.md)。

## 致谢

- ouncebrew（kaiHEN / libounce / ounce-devkit / kaihen-updater。重载方式参考了 kaihen-updater）
- MarioMasta64（Issue #3 / #4 的提议）
- Doofenshmirtz-Homebrew-Incorporated（okaihen）
- Olmectron（nx2-flow）、SeanHeuc（kaiHEN fork）
- 附带字体：Noto Sans CJK JP（SIL Open Font License 1.1，见 `tools/licenses/`）

## 关于作者

我住在日本，自称点子王。我想我有好奇心和想象力，但完全不会编程，所以那方面就交给可靠的搭档了。向世界各地的先驱者致敬。另外，请多多发来你们的意见和注意到的边缘情况——越多越好。

## 许可证

GPL-3.0-or-later（[LICENSE](LICENSE)）。
