/*
 * @Time    : 2026/6/26 20:31:34
 * @Author  : 墨烟行(GitHub UserName: CloudSwordSage)
 * @File    : main.cpp
 * @Desc    : 主用程序入口点
 * @License : Apache License 2.0
 */
#include <QApplication>
#include <QDebug>
#include <QIcon>

#include "core/ConfigManager.hpp"
#include "core/HotkeyManager.hpp"
#include "core/ClipboardInserter.hpp"

#include "ui/SettingsWindow.hpp"
#include "ui/PopupMenu.hpp"
#include "ui/TrayManager.hpp"

int main(int argc, char * argv[]) {
    QApplication app(argc, argv);
    QApplication::setApplicationName("TabType");
    QApplication::setQuitOnLastWindowClosed(false);

    app.setWindowIcon(QIcon(":/icons/app.ico"));

    ConfigManager & config = ConfigManager::instance();
    config.load();

    SettingsWindow settingsWindow;
    PopupMenu popupMenu;
    TrayManager trayManager(&settingsWindow);

    HotkeyManager hotkeyManager;
    if (config.isFeatureEnabled()) {
        hotkeyManager.setHotkey(config.getHotkey(), config.getHotkeyNativeVk());
    } else {
        hotkeyManager.setHotkey(QKeySequence(), 0);
    }
    hotkeyManager.setLongPressThreshold(config.getLongPressThresholdMs());

    QObject::connect(
        &hotkeyManager,
        &HotkeyManager::singleClickTriggered,
        &app,
        [&]() {
            if (!config.isFeatureEnabled()) {
                return;
            }
            QString text = config.getSingleClickText();
            if (!text.isEmpty()) {
                ClipboardInserter::insertText(text);
            }
        },
        Qt::QueuedConnection
    );

    QObject::connect(
        &hotkeyManager,
        &HotkeyManager::longPressStarted,
        &app,
        [&]() {
            if (!config.isFeatureEnabled()) {
                return;
            }
            QStringList items = config.getLongPressItems();
            if (!items.isEmpty()) {
                popupMenu.showAtCursor(items);
            }
        },
        Qt::QueuedConnection
    );

    QObject::connect(
        &hotkeyManager,
        &HotkeyManager::wheelScrolledUp,
        &app,
        [&]() {
            if (!config.isFeatureEnabled()) {
                return;
            }
            popupMenu.scrollUp();
        },
        Qt::QueuedConnection
    );

    QObject::connect(
        &hotkeyManager,
        &HotkeyManager::wheelScrolledDown,
        &app,
        [&]() {
            if (!config.isFeatureEnabled()) {
                return;
            }
            popupMenu.scrollDown();
        },
        Qt::QueuedConnection
    );

    QObject::connect(
        &hotkeyManager,
        &HotkeyManager::longPressFinished,
        &app,
        [&]() {
            popupMenu.hide();
            if (!config.isFeatureEnabled()) {
                return;
            }
            QString selectedText = popupMenu.getSelectedText();
            if (!selectedText.isEmpty()) {
                ClipboardInserter::insertText(selectedText);
            }
        },
        Qt::QueuedConnection
    );

    QObject::connect(&config, &ConfigManager::configChanged, &app, [&]() {
        if (config.isFeatureEnabled()) {
            hotkeyManager.setHotkey(config.getHotkey(), config.getHotkeyNativeVk());
        } else {
            hotkeyManager.setHotkey(QKeySequence(), 0);
            popupMenu.hide();
        }
        hotkeyManager.setLongPressThreshold(config.getLongPressThresholdMs());
    });

    qDebug() << "=== TabType is running in system tray ===";

    return app.exec();
}
