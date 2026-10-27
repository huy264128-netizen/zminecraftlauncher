# 项目协作说明

## 项目现状

Z Minecraft Launcher（ZML）是一个使用 C++23、Qt 6 Widgets 开发的 Minecraft 启动器。目前仓库主要包含窗口和标签页原型，以及 JSON 配置读写组件。`README.md` 中的内嵌 JVM、自动查找前置、服务器、新闻等属于计划功能，不能当成已有实现。

## 代码位置

- `src/Main/main.cpp`：创建 `QApplication`、注册测试页面并启动主窗口。
- `include/Gui/`、`src/Gui/`：无边框主窗口、顶部栏、标签注册和页面切换。`HomePage` 仍是占位文件。
- `include/AppContext/`、`src/AppContext/`：运行环境和配置文件路径，以及 JSON 配置管理器。`AppContext` 启动时注册并读取在线、离线账号列表；`scanJvm()` 仅有声明。
- `include/Account/`、`src/Account/`：账号资料接口和令牌模型。账号启动参数及状态更新仍是占位实现。
- `include/Download/`、`src/Download/`：共享下载任务、下载后端接口，以及自管 aria2 RPC 进程。Linux 安装实现位于 `src/Download/linux/`；Windows 在 `src/Download/win/` 用 Qt Network 下载 x64 上游包或 ARM64 原生构建到本地应用数据目录，校验后使用系统 PowerShell 解压。使用说明见 `docs/DownloadManager.md`。
- `CMakeLists.txt`：自动收集 `src/<模块>/*.cpp`、`include/<模块>/*.hpp`，链接 Qt6 Core、Gui、Network、Widgets 和 Qt6Keychain；平台源码目录支持 Windows 和 Linux。

## 构建与验证

需要 CMake 3.20 及以上、支持 C++23 的编译器、Qt 6 和 Qt6Keychain。可在仓库根目录运行：

```sh
cmake -S . -B build
cmake --build build -j2
```

当前没有自动化测试。修改界面后，除编译外还应手动检查顶部标签切换、窗口拖动、最小化和关闭按钮。

## 修改约定

- 公共头文件放在 `include/<模块>/`，实现放在 `src/<模块>/`；新增文件应符合 `CMakeLists.txt` 的收集路径。
- GUI 页面按 `TabManager::createTab()` 的顺序注册；顶部标签和 `tabContents` 使用相同索引。窗口使用这些页面时，`TabManager` 必须保持有效。
- `KVConfigManager` 绑定变量引用，`ArrayConfigManager<T>` 绑定列表引用；被绑定对象必须比管理器存活更久。改动配置字段时，同时检查绑定、默认值和读写的 JSON 结构。
- `ArrayConfigManager<T>` 构造时调用 `T::configureConfig(ArrayConfigManager<T>&)` 注册字段；新增数组配置类型时，在该类型中声明并实现这个静态方法。
- 配置文件不存在时，`KVConfigManager` 恢复绑定时的默认值，`ArrayConfigManager<T>` 保留列表当前值；`AppContext` 直接读取所有已注册的管理器，无需另存文件路径列表。
- 数组配置中的敏感 `QString` 字段通过 `bindKeychain()` 注册，不能同时用 `bind()` 写入 JSON。启用时还需设置稳定的 Keychain 命名空间，并用 `bindKeychainIdentity()` 注册唯一且持久的元素 ID。调用方应使用 `readAsync()` / `writeAsync()` 的完成回调处理结果；系统 Keychain 不可用时不会回退为明文。
- 在线账号的 `refreshToken` 存在 Keychain，`uuid` 是稳定 ID；其他账号元数据写入 `onlineProfiles.json`。离线账号写入 `offlineProfiles.json`。在线账号读写是异步的，使用列表或依赖写入结果前需等待操作完成。
- `DownloadTaskPtr` 使用 `QSharedPointer`，任务与下载管理器在同一 Qt 线程访问。GUI 监听 `taskChanged`，按需调用 `refreshTask` 更新进度。Linux 安装表先匹配 `ID`，再依次匹配 `ID_LIKE`；提权仅通过 `pkexec` 执行固定包管理器和参数，不经过 shell。安装完成前需保持管理器存活。
- aria2 的查找统一使用 `AriaInstaller::executablePath()`；Windows 优先本地数据目录，其次 `PATH`。Windows 自动下载支持 x64、ARM64；ARM64 使用 minnyres/aria2-windows-arm64 的原生构建。更新发布版本时同步核对下载地址、压缩包目录布局和 SHA-256，不要将 x64 模拟执行标成 ARM64 原生支持。
- 注释描述实际行为和必要的约束。预留接口应明确标明尚未实现，不要把 `README.md` 中的计划功能写成已完成。
- 保留工作区现有改动；修改前先查看 `git status`，不要覆盖其他人的未提交内容。
