/*
 * @Time    : 2026/6/26 23:19:09
 * @Author  : 墨烟行(GitHub UserName: CloudSwordSage)
 * @File    : TrayManager.hpp
 * @Desc    : 系统托盘图标管理器类，用于管理系统托盘图标和菜单
 * @License : Apache License 2.0
 */
#pragma once

#include <QObject>
#include <QSystemTrayIcon>
#include <QMenu>
#include <QAction>

class SettingsWindow;

class TrayManager : public QObject {
        Q_OBJECT

    public:
        explicit TrayManager(
            SettingsWindow * settingsWindow,
            QObject * parent = nullptr
        );
        ~TrayManager() override;

    private slots:
        void onTrayIconActivated(QSystemTrayIcon::ActivationReason reason);
        void onOpenSettings();
        void onReloadConfig();
        void onFeatureEnabledToggled(bool isEnabled);
        void onQuit();

    private:
        QSystemTrayIcon * m_trayIcon;
        QMenu * m_trayMenu;
        QAction * m_featureEnabledAction;
        SettingsWindow * m_settingsWindow;
};
