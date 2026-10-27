#pragma once

#include "qcontainerfwd.h"
#include "qdatetime.h"
#include "qhashfunctions.h"
#include <QStringList>
#include <qkeysequence.h>
#include <quuid.h>
template <typename T> class ArrayConfigManager;
// 计划支持的账号类型；对应的登录流程尚未实现。
enum class ProfileType{
    online,
    offline,
    custom
};
// 启动参数与登录状态的抽象接口，目前尚无可用的具体实现。
class Profile {
public:
  // 实现类需说明自己支持的启动参数格式。
  bool supportModernBoot = false;
  bool supportLegacyBoot = false;
  QString displayName;
  QString discription;
  ProfileType type = ProfileType::custom;
  virtual ~Profile() = default;
  // 返回启动游戏所需的账号参数；具体格式由实现类决定。
  [[nodiscard]] virtual QStringList getModernArguments() = 0;
  [[nodiscard]] virtual QStringList getLegacyArguments() = 0;
  // 刷新或检查账号状态。
  virtual void updateStatus() = 0;
};
// 带有效期的令牌；过期检查目前只有声明，没有实现。
struct AccessToken{
    QString value;
    QDateTime expiresAt;
    [[nodiscard]] bool isExpired() const;
};
// 微软账号资料的预留类型；认证流程和虚函数实现仍待完成。
class MicrosoftOnlineProfile : public Profile {
    public:
    QString username;
    QUuid uuid;
    QString xuid;
    QString refreshToken;
    AccessToken xboxLiveToken;
    AccessToken xstsToken;
    AccessToken minecraftAccessToken;
    static void configureConfig(ArrayConfigManager<MicrosoftOnlineProfile> &manager);
    MicrosoftOnlineProfile();
    QStringList getModernArguments() override final;
    QStringList getLegacyArguments() override final;
    void updateStatus() override final;
};
class OfflineProfile : public Profile {
public:
    QString username;
    QUuid uuid;
    static void configureConfig(ArrayConfigManager<OfflineProfile> &manager);
    OfflineProfile();
        QStringList getModernArguments() override final;
        QStringList getLegacyArguments() override final;
        void updateStatus() override final;
};
