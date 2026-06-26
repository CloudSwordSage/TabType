/*
 * @Time    : 2026/6/26 23:19:39
 * @Author  : 墨烟行(GitHub UserName: CloudSwordSage)
 * @File    : TrayManager.cpp
 * @Desc    : 托盘图标管理类，用于管理托盘图标和菜单
 */
#include "ui/TrayManager.hpp"
#include "ui/SettingsWindow.hpp"
#include <QApplication>
#include <QStyle>
#include <QIcon>

TrayManager::TrayManager(SettingsWindow * settingsWindow, QObject * parent)
    : QObject(parent), m_settingsWindow(settingsWindow) {
    m_trayIcon = new QSystemTrayIcon(this);
    QIcon icon(":/icons/app.ico");
    m_trayIcon->setIcon(icon);
    m_trayIcon->setToolTip("TabType - 快速文本插入工具");

    m_trayMenu = new QMenu();

    QAction * settingsAction = m_trayMenu->addAction("打开设置");
    m_trayMenu->addSeparator();
    QAction * quitAction = m_trayMenu->addAction("退出");

    m_trayIcon->setContextMenu(m_trayMenu);

    connect(
        m_trayIcon,
        &QSystemTrayIcon::activated,
        this,
        &TrayManager::onTrayIconActivated
    );
    connect(
        settingsAction,
        &QAction::triggered,
        this,
        &TrayManager::onOpenSettings
    );
    connect(quitAction, &QAction::triggered, this, &TrayManager::onQuit);

    m_trayIcon->show();
}

TrayManager::~TrayManager() {
    delete m_trayMenu;
}

void TrayManager::onTrayIconActivated(
    QSystemTrayIcon::ActivationReason reason
) {
    if (reason == QSystemTrayIcon::Trigger) {
        onOpenSettings();
    }
}

void TrayManager::onOpenSettings() {
    if (m_settingsWindow) {
        m_settingsWindow->show();
        m_settingsWindow->raise();
        m_settingsWindow->activateWindow();
    }
}

void TrayManager::onQuit() {
    QApplication::quit();
}
