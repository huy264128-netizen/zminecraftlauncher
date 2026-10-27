# 下载模块

`AriaManager` 通过平台安装器查找 aria2。Linux 从 `PATH` 查找，缺失时按发行版选择包管理器，通过 `pkexec` 请求桌面 polkit 授权。Windows 优先查找启动器数据目录中的本地副本，再查找 `PATH`，缺失时用 Qt Network 下载官方 ZIP 包。安装成功后启动自己的 aria2 子进程。RPC 仅监听本机，使用每次启动生成的令牌。管理器销毁时关闭它启动的 aria2 进程。

## 使用

```cpp
auto *manager = new AriaManager(window);
QObject::connect(manager, &DownloadManager::taskChanged, window,
                 [](const DownloadTaskPtr &task) {
  // 更新 GUI；state()、completedBytes()、totalBytes() 可用于显示状态和进度。
});
DownloadTaskPtr task = manager->download(
    {"https://example.org/file.zip"}, "/path/to/downloads", "file.zip");
```

`download()` 立即返回共享任务指针，安装、启动及提交下载均异步完成。提交后会自动查询一次状态；GUI 可用自己的定时器调用 `manager->refreshTask(task)` 持续更新。任务数据应在管理器所在线程访问，`QSharedPointer` 负责共享生命周期。

也可以只准备引擎，再发送 RPC。`sendRpc()` 自动加入授权令牌，调用者只传业务参数：

```cpp
manager->ensureReady([manager](bool ok, const QString &error) {
  if (!ok) {
    // 显示 error，例如用户取消授权、包不存在或 RPC 启动失败。
    return;
  }
  manager->sendRpc("aria2.getVersion", {},
                   [](const QJsonValue &result, const QString &error) {
    // 处理结果或错误。
  });
});
```

整个流程需要 Qt 事件循环。安装期间必须保持管理器存活，包管理器事务开始后不提供强制取消接口。授权被取消或系统不支持自动安装时，回调或任务错误中会返回原因。

## Linux 安装表

读取 `/etc/os-release`，失败时读取 `/usr/lib/os-release`。先匹配 `ID`，再按顺序匹配 `ID_LIKE` 中的每个标识，并检查所选包管理器是否存在。

| 标识 | 安装命令 |
| --- | --- |
| debian、ubuntu | `apt-get install -y aria2` |
| fedora、rhel、centos | `dnf install -y aria2` |
| arch | `pacman -S --needed --noconfirm aria2` |
| opensuse、suse | `zypper --non-interactive install aria2` |
| alpine | `apk add aria2` |

命令通过 `QProcess` 分别传递程序和参数。映射未命中、没有对应包管理器、没有 `pkexec` 或没有可用桌面认证代理时，会返回错误并由调用方处理。安装只使用系统已有的软件源。

## Windows 下载

使用 `QNetworkAccessManager` 下载 Windows x64 或 ARM64 ZIP 包，流式保存并核对固定 SHA-256。x64 使用 aria2 上游 `1.37.0` 发布包；上游没有 Windows ARM64 包，因此 ARM64 使用 [minnyres/aria2-windows-arm64 的 v1.37.0 原生构建](https://github.com/minnyres/aria2-windows-arm64/releases/tag/v1.37.0)，不依赖 x64 模拟。i386 不再提供自动下载。

下载完成后，通过系统 Windows PowerShell 的 `Expand-Archive` 解压，再将发布内容移入：

```text
QStandardPaths::AppLocalDataLocation/tools/aria2/aria2-1.37.0-win-64bit-build1/
QStandardPaths::AppLocalDataLocation/tools/aria2/aria2-1.37.0-win-arm64/
```

`AppLocalDataLocation` 在 Windows 上位于用户本地应用数据目录，具体路径由 Qt 的应用名和组织名决定。x64 包含带顶层目录的完整发布文件，ARM64 包的可执行文件位于 ZIP 根目录，两种布局分别处理，随包文件均保留。失败的下载与解压临时目录会清理；已存在的有效本地副本直接复用，无需写入 `PATH` 或管理员授权。

任务没有跨启动持久化或自动恢复机制。

参考：[os-release 规范](https://www.freedesktop.org/software/systemd/man/latest/os-release.html)、[aria2 RPC 手册](https://aria2.github.io/manual/en/html/aria2c.html)、[pkexec 手册](https://www.freedesktop.org/software/polkit/docs/latest/pkexec.1.html)。
