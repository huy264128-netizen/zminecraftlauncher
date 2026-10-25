#include "qcontainerfwd.h"
#include "qdatetime.h"
#include "qhashfunctions.h"
#include <QStringList>
enum class ProfileType{
    online,
    offline,
    custom
};
class Profile {
public:
  bool supportModernBoot;
  bool supportLegacyBoot;
  QString displayName;
  QString discription;
  ProfileType type;
  virtual ~Profile() = default;
  [[nodiscard]] virtual QStringList getModernArguments() = 0;
  [[nodiscard]] virtual QStringList getLegacyArguments() = 0;
  virtual void updateStatus() = 0;
};
struct AccessToken{
    QString value;
    QDateTime expiresAt;
    [[nodiscard]] bool isExpired() const;
};
class MicrosoftOnlineProfile:Profile {
    QString username;
    QString uuid;
    QString xuid;
    QString refreshToken;
    AccessToken xboxLiveToken;
    AccessToken xstsToken;
    AccessToken minecraftAccessToken;
    public:
    MicrosoftOnlineProfile();
    QStringList getModernArguments() override final;
    QStringList getLegacyArguments() override final;
    void updateStatus() override final;
};
