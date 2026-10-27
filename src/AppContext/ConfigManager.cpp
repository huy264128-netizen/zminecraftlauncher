#include "AppContext/ConfigManager.hpp"
#include <utility>

KVConfigManager::KVConfigManager(QString configFilePath)
    : File{std::move(configFilePath)} {}

void KVConfigManager::bind(QString key, int &value) {
  bind(std::move(key), value, value);
}

void KVConfigManager::bind(QString key, int &value, int defaultValue) {
  intDefaults.emplace(key, defaultValue);
  intConfigs.emplace(std::move(key), std::ref(value));
}

void KVConfigManager::bind(QString key, QString &value) {
  bind(std::move(key), value, value);
}

void KVConfigManager::bind(QString key, QString &value, QString defaultValue) {
  stringDefaults.emplace(key, std::move(defaultValue));
  stringConfigs.emplace(std::move(key), std::ref(value));
}

void KVConfigManager::bind(QString key, bool &value) {
  bind(std::move(key), value, value);
}

void KVConfigManager::bind(QString key, bool &value, bool defaultValue) {
  boolDefaults.emplace(key, defaultValue);
  boolConfigs.emplace(std::move(key), std::ref(value));
}

void KVConfigManager::read() {
  // 每次读取都先重置，避免缺失的键沿用上一次读取的旧值。
  for (const auto &[key, binding] : intConfigs) {
    binding.get() = intDefaults.at(key);
  }
  for (const auto &[key, binding] : stringConfigs) {
    binding.get() = stringDefaults.at(key);
  }
  for (const auto &[key, binding] : boolConfigs) {
    binding.get() = boolDefaults.at(key);
  }

  // 首次运行没有配置文件时，绑定值保持上面设置的默认值。
  if (!QFile::exists(File))
    return;

  QFile file(File);
  if (!file.open(QIODevice::ReadOnly)) {
    qWarning() << "Failed to open config file" << File << file.errorString();
    return;
  }

  QJsonParseError parseError;
  const QJsonDocument doc =
      QJsonDocument::fromJson(file.readAll(), &parseError);
  if (parseError.error != QJsonParseError::NoError) {
    qWarning() << "Failed to parse config file" << File
               << parseError.errorString();
    return;
  }
  if (!doc.isObject()) {
    qWarning() << "Expected a JSON object in config file" << File;
    return;
  }

  const QJsonObject object = doc.object();
  // 只处理已绑定的键；类型不匹配时使用对应的默认值。
  for (auto field = object.constBegin(); field != object.constEnd(); ++field) {
    const auto &key = field.key();
    const QJsonValue &jsonValue = field.value();

    if (const auto binding = intConfigs.find(key); binding != intConfigs.end()) {
      binding->second.get() = jsonValue.toInt(intDefaults.at(key));
    } else if (const auto binding = stringConfigs.find(key);
               binding != stringConfigs.end()) {
      binding->second.get() = jsonValue.toString(stringDefaults.at(key));
    } else if (const auto binding = boolConfigs.find(key);
               binding != boolConfigs.end()) {
      binding->second.get() = jsonValue.toBool(boolDefaults.at(key));
    }
  }
}

void KVConfigManager::write() {
  // 按当前变量值重建整个 JSON 对象，旧文件中的未绑定键不会保留。
  QJsonObject object;
  for (const auto &[key, value] : intConfigs) {
    object.insert(key, value.get());
  }
  for (const auto &[key, value] : stringConfigs) {
    object.insert(key, value.get());
  }
  for (const auto &[key, value] : boolConfigs) {
    object.insert(key, value.get());
  }

  QFile file(File);
  if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
    qWarning() << "Failed to open config file for writing" << File
               << file.errorString();
    return;
  }
  if (file.write(QJsonDocument(object).toJson()) == -1) {
    qWarning() << "Failed to write config file" << File << file.errorString();
  }
}
