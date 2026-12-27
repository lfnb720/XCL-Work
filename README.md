# XCL work · 开发者工作台

**XCL work 0.1.2** 是 XCL 的独立开发者桌面工具，用 **C++20 + Qt6** 编写，面向 Windows 10/11 x64。延续 XCL 的紫色玻璃卡片、连体侧栏与液态按钮风格，把「AI 皮肤工坊 / 给 XCL 找 Bug / Fabric 模组工厂」放进一个应用。

- 官网：<https://xclmc.cn>
- 官方下载：<https://xclmc.cn/#work>
- XCL 启动器（独立仓库，MIT）：<https://github.com/lfnb720/Xray-Craft-Launcher>
- 问题反馈：<https://github.com/lfnb720/XCL-Work/issues>

> 本仓库是 XCL work 0.1.2 的公开源码（MIT）。**没有包含** API Key、本机账号数据、模型权重或预编译安装包 / 运行库。

---

## 功能

| 模块 | 能做什么 |
|---|---|
| **本地账号** | 昵称 + 密码注册/登录；PBKDF2-HMAC-SHA256（120,000 次迭代 + 随机盐）保存，不存明文；账号只保存在本机。忘记密码会跳转 XCL 官网，不提供云端找回。 |
| **AI 选择** | 三个工具默认使用 **XCL AI 云端服务**（`https://xclmc.cn/api/ai/v1`，OpenAI 兼容）；可切换到 **DeepSeek R1 / V3** 或**自定义 OpenAI 兼容服务**（地址 / 模型 / API Key，支持连接测试）。也可改回本机 7B 或局域网网关。 |
| **皮肤工坊** | 输入一句灵感，AI 给出名称、配色与图案方案，XCL work **本地渲染** 64×64 经典皮肤（4px 手臂）；支持离线快速生成、作品墙收藏、重新载入和导出 PNG。不是扩散图像模型，不调用图像生成服务。 |
| **Bug 猎手** | 选择 XCL 源码目录和 `.cpp/.h` 文件，自动附带带行号源码与本地预扫线索（TODO、`catch(...)`、强转等），让 AI 输出按严重级别与 `文件:行号` 定位的 Markdown 报告，可导出 `.md`。 |
| **模组工厂** | 输入模组名称、Mod ID、玩法想法和输出目录，生成可编译的 **Fabric 1.20.1 / Java 17** 工程：XCL AI 做简易物品设计 + 本地模板生成，或由 DeepSeek R1 生成更完整的 Java 文件；附带 Gradle wrapper、`fabric.mod.json`、图标与 README。XCL work 只写入工程，不自动执行 Gradle。 |

### 界面与交互

- 无边框窗口、连体侧栏、紫色玻璃卡片和液态按钮；
- 支持浅色主题、窗口缩放和系统缩放；不包含深色主题与多语言；
- 生成内容仅供参考，发布模组前请人工检查并在游戏中测试。

---

## 快速开始

### 1. 运行

从官网下载便携版并解压，双击 `XCL-Work.exe`。免安装、无控制台窗口；如果目标电脑缺少 VC++ 运行库，请先安装 Microsoft Visual C++ Redistributable（x64）。

### 2. 注册 / 登录

- 首次打开进入登录页 → 「注册」 → 填写昵称（不要填真实姓名）、密码（至少 8 位）和确认密码。
- 账号只保存在本机，不联网校验、不同步。登录页的「忘记密码？」会打开 XCL 官网提示；如确实忘记本地密码，可关闭程序后删除数据目录中的 `accounts.json` 重新注册（设置与皮肤作品不受影响）。
- 密码只保存为 PBKDF2 摘要；本地账号不等同于 XCL 官网账号。

### 3. 配置 AI

#### 方案 A：XCL AI（默认，推荐）

- 默认地址：`https://xclmc.cn/api/ai/v1`，模型：`xcl-assistant`，API Key 可留空。
- 不填卡密时可使用 XCL AI 的免费体验额度；免费次数、每日预算与积分规则以 <https://xclmc.cn/ai/> 页面及实际服务为准。
- 填爱发电购买的 XCL AI 卡密到 **API Key**，即可按积分使用；查积分 / 合并充值：<https://xclmc.cn/ai/>。
- 皮肤工坊、Bug 猎手、模组工厂的「简易物品模组」模式都可以直接用 XCL AI。

#### 方案 B：DeepSeek（可选增强）

1. 到 <https://platform.deepseek.com> 创建 API Key（账户需有余额）。
2. 进入 **AI 选择 → DeepSeek**，填 API Key，必要时修改服务地址，点「保存 AI 配置」。
3. 模型名固定：R1 = `deepseek-reasoner`，V3 = `deepseek-chat`，两档共用这里的 Key 与地址。

#### 方案 C：自定义 / 本地 OpenAI 兼容服务

「自定义 AI」可填任意支持 `POST /chat/completions` 与 SSE 流的 OpenAI 兼容服务，例如 vLLM、Ollama 网关或自建网关。

- 想完全离线或使用本机模型：可参考 XCL 仓库的 `assistant/` 与 `server/`，自行准备模型服务后把地址改为 `http://127.0.0.1:8080/v1`。
- 本仓库**不包含模型权重**，也不包含任何云端 API Key。

> API Key 以明文保存在本机数据目录的 `settings.ini` 中，不会上传到 XCL work 自己的服务器。请不要在共用电脑上保存自己的 Key。

### 4. 三个工具

- **皮肤工坊**：输入灵感 → 「让 AI 生成皮肤」→ 预览、自动收藏、导出 PNG；也可以点「离线快速生成」。
- **Bug 猎手**：选择源码目录和文件 → 「让 AI 找 Bug」→ 等待报告 → 「导出 Markdown…」。
  - 默认会尝试探测常见位置（如 `../XCL`、`../Xray-Craft-Launcher`、当前目录 / 用户主目录下的 `XCL`、`C:/XCL` 等）。
  - 找不到时手动填写 XCL 源码目录（含 `src` 文件夹），或用环境变量 `XCL_SOURCE_DIR` 指定。
  - 只会把你勾选的源码和预扫描线索发送给当前选择的 AI 服务；不要勾选含敏感信息的文件。
- **模组工厂**：填写名称 / Mod ID / 想法 / 输出目录 → 「一键制作模组」。
  - 无 Key 或 XCL AI 模式：AI 只输出一个小的物品设计 JSON，本地模板生成完整工程（物品、右键状态效果、提示语、配方等）；AI 返回格式不规范时会宽松解析，连接失败时自动用本地模板兜底。
  - DeepSeek R1 模式：R1 生成多个源文件，XCL work 校验路径与 JSON 后写入；生成代码的质量与可编译性需自行检查。
  - 生成后在工程目录用 **JDK 17 或 21** 执行 `gradlew.bat build --no-daemon`；首次需要联网下载 Gradle 与 Fabric 依赖。产物位于 `build/libs/`，可复制到 XCL 的 `mods` 目录。

### 5. 不配置 AI 也能测试（mock）

仓库自带 OpenAI 兼容 mock 服务，用于在没有 API Key 的情况下走通界面与请求链路：

```powershell
python tools\mock_deepseek.py --port 8099
```

然后进入 **AI 选择 → 自定义 AI**：

- 服务地址：`http://127.0.0.1:8099/v1`
- 模型：`mock-r1`
- 将三个工具的 AI 都切换为「自定义 AI」并保存，即可运行皮肤、Bug 与模组流程。

自动端到端自测入口（真实 Qt 控件 + mock）：

```powershell
# 先启动上面的 mock，再从仓库根目录运行
.\build\XCL-Work.exe --selftest .\docs\selftest
```

自测会依次覆盖登录/注册、AI 配置、皮肤、Bug 报告与模组生成，并把截图与日志写入指定目录。`docs/selftest/` 是运行产物，不纳入版本库。

---

## 从源码构建

环境：Windows 10/11 x64、Visual Studio 2022+（MSVC 的「使用 C++ 的桌面开发」）、Qt 6.12（`msvc2022_64`，需要 Core / Gui / Widgets / Network）、CMake ≥ 3.24；Ninja 可选。

```powershell
# 先进入 x64 Native Tools / vcvars64 环境（路径按本机 Visual Studio 安装调整）
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"

# 配置（Qt 路径按自己的安装位置修改）
"C:\Qt\Tools\CMake_64\bin\cmake.exe" -S . -B build -G Ninja `
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=C:/Qt/6.12.0/msvc2022_64

# 编译
"C:\Qt\Tools\CMake_64\bin\cmake.exe" --build build -j 8

# 部署 Qt 运行库（把 Qt DLL 放到 exe 旁）
C:\Qt\6.12.0\msvc2022_64\bin\windeployqt.exe --release --no-translations build\XCL-Work.exe
```

- 产物：`build\XCL-Work.exe`（Qt6 DLL 会由 `windeployqt` 复制到 exe 旁）。
- 也可在 Visual Studio 中直接打开本目录的 `CMakeLists.txt` 构建。
- 打包脚本：`scripts\package.ps1`（把 exe 与 Qt 运行库复制到 `dist\XCL-Work\`，并生成 zip；可用 `-Qt` 指定 Qt 根目录）。

---

## 仓库结构

```text
src/                       Qt6 / C++20 源码
  main.cpp                 入口、命令行 --selftest
  MainWindow.*             无边框窗口、标题栏、登录注册、首页、设置与侧栏
  PagesAi.cpp              AI 选择（工具分配、服务配置、连接测试）
  PagesSkin.cpp            皮肤工坊
  PagesBug.cpp             Bug 猎手
  PagesMod.cpp             模组工厂
  AiService.*              OpenAI 兼容流式客户端（XCL AI / DeepSeek / 自定义）
  AuthStore.*              本地账号（PBKDF2）与 settings.ini
  SkinForge.*              AI 方案解析 + 64×64 皮肤渲染
  ModFactory.*             AI 响应校验 + Fabric 1.20.1 工程生成
  BugHunter.*              源码扫描、上下文与提示词
  FluidButton.*            液态按钮组件
  Theme.* / UiHelpers.h    样式与小组件
  SelfTest.cpp             真实控件端到端自测
res/                       应用图标与 Windows 版本资源
resources/
  fabric-wrapper/          内置 Gradle 8.11.1 wrapper（脚本、jar、properties）与模组图标
  fabric-template/         可复现的 Fabric 1.20.1 模板、渲染脚本与版本清单
tools/mock_deepseek.py     本地 mock AI 服务（端到端测试用）
scripts/package.ps1        便携版打包
CMakeLists.txt / app.qrc   构建与 Qt 资源
VERSION                    0.1.2
```

构建产物（`build/`、`dist/`）、运行数据（`data/`）、`docs/selftest/` 与内部调研材料不在仓库中，已由 `.gitignore` 排除。

---

## Fabric 模组模板

模组工厂固定生成 **Minecraft 1.20.1 + Fabric** 工程：

| 组件 | 版本 |
|---|---|
| Minecraft | 1.20.1 |
| Yarn mappings | 1.20.1+build.10 |
| Fabric Loader | 0.20.1 |
| Fabric API | 0.92.13+1.20.1 |
| Fabric Loom | 1.9.2 |
| Gradle wrapper | 8.11.1（带官方 SHA-256 校验） |
| Java 编译目标 | 17（JDK 17 或 21 运行 Gradle） |

- `resources/fabric-wrapper/` 是应用打包进 Qt 资源、生成模组时复制出去的 Gradle wrapper。
- `resources/fabric-template/` 是可供手工复用的完整模板，附 `render.ps1` 与 `manifest.json`；使用说明见 [resources/fabric-template/README.md](resources/fabric-template/README.md)。
- 默认 wrapper 使用可达性更好的镜像地址，并保留 Gradle 官方 `distributionSha256Sum`；如果网络环境不同，可把 `gradle-wrapper.properties` 的 `distributionUrl` 改为 Gradle 官方地址。
- 首次构建需要联网下载 Gradle、Loom 与 Minecraft/Fabric 依赖，缓存后可离线构建。生成工程不会自动运行 Gradle，也不会自动安装 JDK。

---

## 数据与隐私

- **本地优先**：XCL work 不包含遥测、登录服务器、云同步或在线皮肤库；账号与设置不会上传到 XCL。
- **数据目录**：默认是程序旁边的 `data\`（账号 `accounts.json`、设置 `settings.ini`、皮肤作品等）；程序目录不可写时自动回退到 `AppDataLocation` / 「文档」/ 临时目录。设置页会显示实际路径。可用环境变量 `XCLWORK_DATA_DIR` 覆盖。
- **AI Key**：保存在数据目录的 `settings.ini` 中，明文存储、仅本机使用；请自行保护本机与备份。
- **发送给 AI 的内容**：皮肤工坊发送你的文字灵感；Bug 猎手发送勾选的源码与预扫线索；模组工厂发送模组需求。它们会发给你当前选择的 AI 服务（XCL AI 云端、DeepSeek 或自定义网关），不会发到 XCL work 自己的服务器。请勿把密钥、个人信息或不宜外传的源码发给不可信的 AI 服务。
- **本地账号**：只用于本机登录与区分作品，不是 XCL 官网账号；不提供跨设备同步或云端找回。
- 其他可选环境变量：`XCL_SOURCE_DIR`（Bug 猎手源码目录候选）、`XCLWORK_SITE_URL`（测试时覆盖官网地址）。

---

## 已知限制

- 仅支持 Windows x64；界面为浅色主题，无多语言。
- 账号只保存在本机，无云同步和云端找回。
- 皮肤由程序化像素渲染生成，不是扩散图像模型；作品墙是本地收藏，没有在线社区。
- 模组工厂只支持 Fabric 1.20.1；不支持 Forge / NeoForge，也不自动下载 JDK 或自动运行 Gradle。
- AI 生成内容可能存在错误，尤其是让 R1 自由编写的完整模组源码，使用前请审查并实际构建、游戏内测试。
- XCL AI 云端服务需要联网，免费额度与积分规则由官网运营方确定，可能调整；也可以使用自己的 DeepSeek Key 或自建兼容服务。
- 本仓库不包含官方发布的便携版 zip 和 Qt/VC++ 运行时；普通用户请从官网下载安装包。

---

## 开源许可与第三方

本项目代码采用 **MIT License**（见 [LICENSE](LICENSE)），Copyright (c) 2026 tianluoD (XCL work)。

第三方组件：

- **Qt 6**（Qt Group）：LGPLv3 / 商业许可；本仓库不分发 Qt 二进制，请按 Qt 许可使用与部署。
- **Gradle wrapper**：`resources/fabric-wrapper/` 与 `resources/fabric-template/template/gradle/wrapper/` 中的 `gradle-wrapper.jar`、`gradlew`、`gradlew.bat` 及相关配置文件来自 Gradle，遵循 Apache License 2.0；仅用于生成与构建 Fabric 模组工程。
- **Fabric / Fabric Loom / Yarn / Minecraft**：版本与依赖通过 Maven 获取，遵循各自许可与使用条款；Minecraft 是 Mojang Studios 的商标，本项目与 Mojang Studios / Microsoft 无隶属关系。
- 模板生成的项目中的 `LICENSE` 为 MIT 模板文件，版权占位符由生成器替换。替换为你的项目署名后再发布模组。
- XCL AI 云端服务与爱发电购买渠道由项目运营方提供，使用规则以官网为准；本仓库不包含任何真实 API Key 或卡密。

---

*版本：0.1.2 · 维护者：tianluoD · 官网：<https://xclmc.cn> · 关联项目：[XCL — Xray Craft Launcher](https://github.com/lfnb720/Xray-Craft-Launcher)*
