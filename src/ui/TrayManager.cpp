/*
 * @Time    : 2026/6/26 23:19:39
 * @Author  : 墨烟行(GitHub UserName: CloudSwordSage)
 * @File    : TrayManager.cpp
 * @Desc    : 托盘图标管理类，用于管理托盘图标和菜单
 */
#include "ui/TrayManager.hpp"
#include "ui/SettingsWindow.hpp"
#include "core/ConfigManager.hpp"
#include <QApplication>
#include <QStyle>
#include <QIcon>
#include <QSignalBlocker>

TrayManager::TrayManager(SettingsWindow * settingsWindow, QObject * parent)
    : QObject(parent), m_settingsWindow(settingsWindow) {
    m_trayIcon = new QSystemTrayIcon(this);
    QIcon icon(":/icons/app.ico");
    m_trayIcon->setIcon(icon);
    m_trayIcon->setToolTip("TabType - 快速文本插入工具");

    ConfigManager * configManager = &ConfigManager::instance();

    m_trayMenu = new QMenu();

    m_featureEnabledAction = m_trayMenu->addAction("启用功能");
    m_featureEnabledAction->setCheckable(true);
    m_featureEnabledAction->setChecked(configManager->isFeatureEnabled());
    QAction * settingsAction = m_trayMenu->addAction("打开设置");
    QAction * reloadConfigAction = m_trayMenu->addAction("重载配置文件");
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
    connect(
        reloadConfigAction,
        &QAction::triggered,
        this,
        &TrayManager::onReloadConfig
    );
    connect(
        m_featureEnabledAction,
        &QAction::toggled,
        this,
        &TrayManager::onFeatureEnabledToggled
    );
    connect(
        configManager,
        &ConfigManager::configChanged,
        this,
        [this, configManager]() {
            const bool isEnabled = configManager->isFeatureEnabled();
            if (m_featureEnabledAction->isChecked() != isEnabled) {
                const QSignalBlocker blocker(m_featureEnabledAction);
                m_featureEnabledAction->setChecked(isEnabled);
            }
            if (m_settingsWindow) {
                m_settingsWindow->setFeatureEnabledChecked(isEnabled);
            }
        }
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

void TrayManager::onReloadConfig() {
    if (!m_settingsWindow) {
        return;
    }

    const bool reloadSucceeded = m_settingsWindow->reloadConfigFromDisk(false);
    if (reloadSucceeded) {
        m_trayIcon->showMessage(
            "TabType",
            "已从配置文件重载设置。",
            QSystemTrayIcon::Information
        );
        return;
    }

    m_trayIcon->showMessage(
        "TabType",
        "重载配置失败，请检查配置文件是否存在且格式正确。",
        QSystemTrayIcon::Warning
    );
}

void TrayManager::onFeatureEnabledToggled(bool isEnabled) {
    ConfigManager::instance().setFeatureEnabled(isEnabled);
    if (m_settingsWindow) {
        m_settingsWindow->setFeatureEnabledChecked(isEnabled);
    }
}

void TrayManager::onQuit() {
    QApplication::quit();
}
