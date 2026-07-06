/*
 * @Time    : 2026/6/26 23:18:52
 * @Author  : 墨烟行(GitHub UserName: CloudSwordSage)
 * @File    : SettingsWindow.hpp
 * @Desc    : 自定义设置窗口类，用于配置应用参数
 * @License : Apache License 2.0
 */
#pragma once

#include <QWidget>
#include <QKeySequenceEdit>
#include <QPlainTextEdit>
#include <QListWidget>
#include <QListWidgetItem>
#include <QSpinBox>
#include <QCheckBox>

class HotkeyLineEdit;

class SettingsWindow : public QWidget {
        Q_OBJECT

    public:
        explicit SettingsWindow(QWidget * parent = nullptr);
        ~SettingsWindow() override = default;

        void loadConfig();
        bool reloadConfigFromDisk(bool shouldShowFeedback = true);
        void saveConfig();
        void setFeatureEnabledChecked(bool isEnabled);

    protected:
        void closeEvent(QCloseEvent * event) override;

    private:
        void setupUI();
        QListWidgetItem * createEditableLongPressItem(
            const QString & text
        ) const;
        void addListItem();
        void removeListItem();
        void moveListItemUp();
        void moveListItemDown();

        HotkeyLineEdit * m_hotkeyEdit;
        QSpinBox * m_thresholdSpin;
        QPlainTextEdit * m_singleClickEdit;
        QListWidget * m_longPressList;
        QCheckBox * m_featureEnabledCheck;
};
