/*
 * @Time    : 2026/6/26 23:18:41
 * @Author  : 墨烟行(GitHub UserName: CloudSwordSage)
 * @File    : ConfigManager.hpp
 * @Desc    : 配置管理器类，用于加载和保存配置
 * @License : Apache License 2.0
 */

#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QKeySequence>
#include <windows.h>

class ConfigManager : public QObject {
        Q_OBJECT

    public:
        ConfigManager(const ConfigManager &) = delete;
        ConfigManager & operator=(const ConfigManager &) = delete;

        static ConfigManager & instance();

        bool load();
        bool save();

        QKeySequence getHotkey() const;
        DWORD getHotkeyNativeVk() const;
        void setHotkey(const QKeySequence & hotkey, DWORD nativeVk = 0);

        QString getSingleClickText() const;
        void setSingleClickText(const QString & text);

        QStringList getLongPressItems() const;
        void setLongPressItems(const QStringList & items);

        int getLongPressThresholdMs() const;
        void setLongPressThresholdMs(int ms);

        bool isFeatureEnabled() const;
        void setFeatureEnabled(bool isEnabled);

    signals:
        void configChanged();

    private:
        explicit ConfigManager(QObject * parent = nullptr);
        ~ConfigManager() override = default;

        void resetToDefaults();
        QString getConfigFilePath() const;

        QKeySequence m_hotkey;
        DWORD m_hotkeyNativeVk = 0;
        QString m_singleClickText;
        QStringList m_longPressItems;
        int m_longPressThresholdMs = 400;
        bool m_isFeatureEnabled = true;
};
