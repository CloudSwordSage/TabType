/*
 * @Time    : 2026/6/26 23:19:16
 * @Author  : 墨烟行(GitHub UserName: CloudSwordSage)
 * @File    : ConfigManager.cpp
 * @Desc    : 配置管理器类的实现
 * @License : Apache License 2.0
 */
#include "core/ConfigManager.hpp"
#include <QFile>
#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QStandardPaths>
#include <QDebug>

ConfigManager & ConfigManager::instance() {
    static ConfigManager inst;
    return inst;
}

ConfigManager::ConfigManager(QObject * parent) : QObject(parent) {
    resetToDefaults();
}

void ConfigManager::resetToDefaults() {
    m_hotkey = QKeySequence("Ctrl+Alt+T");
    m_hotkeyNativeVk = 0;
    m_singleClickText = "0";
    m_longPressThresholdMs = 400;
    m_isFeatureEnabled = true;

    m_longPressItems =
        {"视频链接失效", "口播字幕不同轨", "口播字幕不一致", "素材内容重复"};
}

QString ConfigManager::getConfigFilePath() const {
    QString homePath =
        QStandardPaths::writableLocation(QStandardPaths::HomeLocation);

    QDir dir(homePath + "/.config/TabType");

    if (!dir.exists()) {
        dir.mkpath(".");
    }

    return dir.filePath("config.json");
}

bool ConfigManager::load() {
    QString filePath = getConfigFilePath();
    QFile file(filePath);

    if (!file.exists()) {
        qDebug() << "Config file not found, using defaults:" << filePath;
        return false;
    }

    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "Failed to open config file for reading:" << filePath;
        return false;
    }

    QByteArray jsonData = file.readAll();
    file.close();

    QJsonParseError error;
    QJsonDocument doc = QJsonDocument::fromJson(jsonData, &error);

    if (error.error != QJsonParseError::NoError) {
        qWarning() << "JSON parse error:" << error.errorString();
        return false;
    }

    QJsonObject root = doc.object();
    resetToDefaults();

    if (root.contains("hotkey")) {
        m_hotkey = QKeySequence(root["hotkey"].toString());
    }
    if (root.contains("hotkeyNativeVk")) {
        m_hotkeyNativeVk = root["hotkeyNativeVk"].toInt();
    }

    if (root.contains("singleClickText")) {
        m_singleClickText = root["singleClickText"].toString();
    }

    if (root.contains("longPressItems")) {
        m_longPressItems.clear();
        QJsonArray itemsArray = root["longPressItems"].toArray();
        for (const QJsonValue & val : itemsArray) {
            m_longPressItems.append(val.toString());
        }
    }

    if (root.contains("longPressThresholdMs")) {
        m_longPressThresholdMs = root["longPressThresholdMs"].toInt();
    }

    if (root.contains("isFeatureEnabled")) {
        m_isFeatureEnabled = root["isFeatureEnabled"].toBool();
    }

    qDebug() << "Configuration loaded successfully from:" << filePath;
    emit configChanged();
    return true;
}

bool ConfigManager::save() {
    QString filePath = getConfigFilePath();
    QFile file(filePath);

    if (!file.open(QIODevice::WriteOnly)) {
        qWarning() << "Failed to open config file for writing:" << filePath;
        return false;
    }

    QJsonObject root;
    root["hotkey"] = m_hotkey.toString();
    root["hotkeyNativeVk"] = static_cast<int>(m_hotkeyNativeVk);
    root["singleClickText"] = m_singleClickText;
    root["longPressThresholdMs"] = m_longPressThresholdMs;
    root["isFeatureEnabled"] = m_isFeatureEnabled;

    QJsonArray itemsArray;
    for (const QString & item : m_longPressItems) {
        itemsArray.append(item);
    }
    root["longPressItems"] = itemsArray;

    QJsonDocument doc(root);
    file.write(doc.toJson(QJsonDocument::Indented));
    file.close();

    qDebug() << "Configuration saved successfully to:" << filePath;
    emit configChanged();
    return true;
}

QKeySequence ConfigManager::getHotkey() const {
    return m_hotkey;
}
DWORD ConfigManager::getHotkeyNativeVk() const {
    return m_hotkeyNativeVk;
}
void ConfigManager::setHotkey(const QKeySequence & hotkey, DWORD nativeVk) {
    if (m_hotkey != hotkey || m_hotkeyNativeVk != nativeVk) {
        m_hotkey = hotkey;
        m_hotkeyNativeVk = nativeVk;
        save();
    }
}

QString ConfigManager::getSingleClickText() const {
    return m_singleClickText;
}
void ConfigManager::setSingleClickText(const QString & text) {
    if (m_singleClickText != text) {
        m_singleClickText = text;
        save();
    }
}

QStringList ConfigManager::getLongPressItems() const {
    return m_longPressItems;
}
void ConfigManager::setLongPressItems(const QStringList & items) {
    m_longPressItems = items;
    save();
}

int ConfigManager::getLongPressThresholdMs() const {
    return m_longPressThresholdMs;
}
void ConfigManager::setLongPressThresholdMs(int ms) {
    if (m_longPressThresholdMs != ms) {
        m_longPressThresholdMs = ms;
        save();
    }
}

bool ConfigManager::isFeatureEnabled() const {
    return m_isFeatureEnabled;
}

void ConfigManager::setFeatureEnabled(bool isEnabled) {
    if (m_isFeatureEnabled != isEnabled) {
        m_isFeatureEnabled = isEnabled;
        const bool saved = save();
        if (!saved) {
            emit configChanged();
        }
    }
}
