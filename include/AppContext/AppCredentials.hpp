#pragma once

#include <QString>

// 可随启动器公开发布的应用标识和令牌。每个服务使用独立的命名空间，
// 按需添加 clientId、appId、appToken 等常量。玩家登录令牌由账号模块管理。
namespace AppCredentials {

namespace Microsoft {
inline const QString clientId =
    QStringLiteral("77127448-5598-40e7-affd-7e5c9272df2d");
} // namespace Microsoft

} // namespace AppCredentials
