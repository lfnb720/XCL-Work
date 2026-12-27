# XCL work · Fabric 1.20.1 模组工程模板

一套可复现的最小 Minecraft 1.20.1 Fabric 模组工程模板：Java 17、Yarn 映射、Fabric Loader、Fabric API、Loom 1.9.2、Gradle 8.11.1（含 Windows `gradlew.bat` 与 wrapper）。没有 Mixin，也没有客户端源码集，渲染后可直接用 `gradlew.bat build` 构建 jar。

> 这是供手工复用与二次开发的模板。XCL work 的模组工厂在应用内使用同一组版本与 Gradle wrapper，由 C++ 生成器直接写出工程，不依赖本目录的渲染脚本。
>
> 机器可读的版本与占位符清单见 [`manifest.json`](manifest.json)；一键渲染脚本见 [`render.ps1`](render.ps1)。

## 已验证版本

| 组件 | 版本 | 说明 |
|---|---|---|
| Minecraft | `1.20.1` | `com.mojang:minecraft:1.20.1` |
| Mappings | Yarn `1.20.1+build.10` | `net.fabricmc:yarn:1.20.1+build.10:v2` |
| Fabric Loader | `0.20.1` | `net.fabricmc:fabric-loader:0.20.1` |
| Fabric API | `0.92.13+1.20.1` | `net.fabricmc.fabric-api:fabric-api:0.92.13+1.20.1` |
| Fabric Loom | `1.9.2` | 需要 Gradle ≥ 8.11、Java 17 |
| Gradle | `8.11.1` | wrapper，带官方 SHA-256 校验 |
| Java | 编译目标 17 | 可用 JDK 17 或 21 运行 Gradle |

版本核对日期：2026-12-27。

## 目录结构

```text
resources/fabric-template/
├─ README.md                 本文件
├─ manifest.json             版本、占位符与文件清单
├─ render.ps1                将 template/ 渲染到目标目录
└─ template/                 模板本体
   ├─ build.gradle
   ├─ settings.gradle
   ├─ gradle.properties
   ├─ gradlew                 Linux/macOS wrapper 脚本
   ├─ gradlew.bat             Windows wrapper 脚本
   ├─ gradle/wrapper/gradle-wrapper.jar
   ├─ gradle/wrapper/gradle-wrapper.properties
   ├─ .gitignore
   ├─ LICENSE                 MIT（带 __MOD_NAME__ 占位符）
   └─ src/main/
      ├─ java/__PACKAGE_PATH__/__MAIN_CLASS__.java
      └─ resources/
         ├─ fabric.mod.json
         └─ assets/__MOD_ID__/
            ├─ icon.png
            └─ lang/{en_us.json, zh_cn.json}
```

## 占位符

共 9 个占位符，全部必须在生成项目时替换：

| 占位符 | 含义 | 示例 |
|---|---|---|
| `__MOD_NAME__` | 模组显示名（单行） | `XCL Test Mod` |
| `__MOD_ID__` | 小写 Mod ID，同时用于资源目录与包名 | `xcltestmod` |
| `__MOD_VERSION__` | 模组版本 | `1.0.0` |
| `__MAVEN_GROUP__` | Maven group | `com.xcl.test` |
| `__PACKAGE__` | Java 包名 | `com.xcl.test.xcltestmod` |
| `__PACKAGE_PATH__` | 包名路径（`packageName` 的点换 `/`） | `com/xcl/test/xcltestmod` |
| `__MAIN_CLASS__` | 主类名（不含包） | `XclTestMod` |
| `__MAIN_CLASS_FQN__` | 主类全限定名 | `com.xcl.test.xcltestmod.XclTestMod` |
| `__MOD_DESCRIPTION__` | 单行描述 | `XCL work test mod...` |

`fabric.mod.json` 中的 `"version": "${version}"` 不要替换，它由 Gradle 从 `gradle.properties` 的 `mod_version` 展开。渲染完成后，项目里不应再有 `__[A-Z0-9_]+__` 残留。

## 使用 render.ps1

在仓库根目录（或任意目录，只要脚本路径正确）执行：

```powershell
pwsh -File resources\fabric-template\render.ps1 `
  -Destination C:\my-mod `
  -ModName "XCL Test Mod" -ModId xcltestmod -ModVersion 1.0.0 `
  -MavenGroup com.xcl.test -PackageName com.xcl.test.xcltestmod `
  -MainClass XclTestMod -Description "XCL work test mod."
```

脚本会复制 `template/`、移动 Java 包目录和资源目录，并替换所有占位符。目标目录必须不存在或为空。

## 构建生成的模组

需要 JDK 17 或 21（`JAVA_HOME` 指向它；系统默认的 Java 版本可能过新，Gradle 8.11.1 不支持）。

```powershell
$env:JAVA_HOME = 'C:\Program Files\Java\jdk-21'
Set-Location C:\my-mod
.\gradlew.bat build --no-daemon
```

- 首次构建需要联网下载 Gradle 8.11.1、Fabric Loom 与 Minecraft/Fabric 依赖；缓存后可离线构建。
- `gradle-wrapper.properties` 默认使用可达性更好的镜像地址，但保留 Gradle 官方 SHA-256 校验（`distributionSha256Sum`）；如镜像不可达，可将 `distributionUrl` 改为 `https://services.gradle.org/distributions/gradle-8.11.1-bin.zip`。
- 构建成功后在 `build/libs/` 得到 `<modid>-<version>.jar`，复制到 XCL 的 `mods` 目录即可。
- 本模板不包含 Mixin 或复杂 API 示例；需要更完整的代码生成时可使用 XCL work 的「模组工厂 → DeepSeek R1」模式，并自行审查生成结果。

## 许可与第三方

- 模板中的 `LICENSE` 为 MIT 模板（版权占位符 `__MOD_NAME__` 会在生成时替换），发布自己的模组前请改成你的署名。
- `gradle-wrapper.jar`、`gradlew`、`gradlew.bat` 与 `gradle-wrapper.properties` 来自 Gradle 的 wrapper 机制，遵循 Apache License 2.0。
- Fabric Loader、Fabric API、Fabric Loom、Yarn / Minecraft 等依赖由 Gradle 从各自仓库获取，遵循各自许可与使用条款。
- Minecraft 是 Mojang Studios 的商标；本项目与其无隶属关系。
