/*
 * @Time    : 2026/6/26 23:19:23
 * @Author  : 墨烟行(GitHub UserName: CloudSwordSage)
 * @File    : SettingsWindow.cpp
 * @Desc    : 设置窗口类，用于配置应用的全局设置
 * @License : Apache License 2.0
 */
#include "ui/SettingsWindow.hpp"
#include "ui/HotkeyLineEdit.hpp"
#include "core/ConfigManager.hpp"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QLabel>
#include <QPushButton>
#include <QCloseEvent>
#include <QSignalBlocker>
#include <QMessageBox>
#include <QSpinBox>
#include <QIcon>

SettingsWindow::SettingsWindow(QWidget * parent) : QWidget(parent) {
    setWindowTitle("TabType 设置");
    setMinimumSize(500, 450);
    setupUI();
    setWindowIcon(QIcon(":/icons/app.ico"));
    loadConfig();
}

void SettingsWindow::setupUI() {
    QVBoxLayout * mainLayout = new QVBoxLayout(this);

    QGroupBox * appStatusGroup = new QGroupBox("应用状态");
    QHBoxLayout * appStatusLayout = new QHBoxLayout(appStatusGroup);
    m_featureEnabledCheck = new QCheckBox("启用功能");
    appStatusLayout->addWidget(m_featureEnabledCheck);
    appStatusLayout->addStretch();
    mainLayout->addWidget(appStatusGroup);

    QGroupBox * hotkeyGroup = new QGroupBox("全局热键");
    QHBoxLayout * hotkeyLayout = new QHBoxLayout(hotkeyGroup);
    hotkeyLayout->addWidget(new QLabel("触发按键:"));
    m_hotkeyEdit = new HotkeyLineEdit();
    hotkeyLayout->addWidget(m_hotkeyEdit);
    mainLayout->addWidget(hotkeyGroup);

    QHBoxLayout * thresholdRow = new QHBoxLayout();
    thresholdRow->addWidget(new QLabel("长按判定时间 (毫秒):"));

    m_thresholdSpin = new QSpinBox();
    m_thresholdSpin->setRange(100, 2000);
    m_thresholdSpin->setSingleStep(50);
    m_thresholdSpin->setSuffix(" ms");
    thresholdRow->addWidget(m_thresholdSpin);
    thresholdRow->addStretch();
    hotkeyLayout->addLayout(thresholdRow);

    mainLayout->addWidget(hotkeyGroup);

    QGroupBox * singleGroup = new QGroupBox("单击插入文本");
    QVBoxLayout * singleLayout = new QVBoxLayout(singleGroup);
    m_singleClickEdit = new QPlainTextEdit();
    m_singleClickEdit->setPlaceholderText(
        "输入按下热键并迅速松开时，要插入的文本..."
    );
    m_singleClickEdit->setMaximumHeight(80);
    singleLayout->addWidget(m_singleClickEdit);
    mainLayout->addWidget(singleGroup);

    QGroupBox * longPressGroup = new QGroupBox("长按弹窗条目 (支持双击编辑)");
    QVBoxLayout * longPressLayout = new QVBoxLayout(longPressGroup);

    m_longPressList = new QListWidget();
    m_longPressList->setEditTriggers(QAbstractItemView::DoubleClicked);
    longPressLayout->addWidget(m_longPressList);

    QHBoxLayout * listBtnLayout = new QHBoxLayout();
    QPushButton * addBtn = new QPushButton("添加");
    QPushButton * removeBtn = new QPushButton("删除");
    QPushButton * upBtn = new QPushButton("上移");
    QPushButton * downBtn = new QPushButton("下移");

    listBtnLayout->addWidget(addBtn);
    listBtnLayout->addWidget(removeBtn);
    listBtnLayout->addStretch();
    listBtnLayout->addWidget(upBtn);
    listBtnLayout->addWidget(downBtn);
    longPressLayout->addLayout(listBtnLayout);

    connect(addBtn, &QPushButton::clicked, this, &SettingsWindow::addListItem);
    connect(
        removeBtn,
        &QPushButton::clicked,
        this,
        &SettingsWindow::removeListItem
    );
    connect(
        upBtn,
        &QPushButton::clicked,
        this,
        &SettingsWindow::moveListItemUp
    );
    connect(
        downBtn,
        &QPushButton::clicked,
        this,
        &SettingsWindow::moveListItemDown
    );
    connect(
        m_thresholdSpin,
        QOverload<int>::of(&QSpinBox::valueChanged),
        this,
        [](int value) {
            ConfigManager::instance().setLongPressThresholdMs(value);
        }
    );
    connect(
        m_hotkeyEdit,
        &HotkeyLineEdit::hotkeyChanged,
        this,
        [](const QKeySequence & seq, DWORD vk) {
            ConfigManager::instance().setHotkey(seq, vk);
        }
    );
    connect(
        m_featureEnabledCheck,
        &QCheckBox::toggled,
        this,
        [this](bool isEnabled) {
            ConfigManager::instance().setFeatureEnabled(isEnabled);
        }
    );

    mainLayout->addWidget(longPressGroup);

    QHBoxLayout * bottomLayout = new QHBoxLayout();
    QPushButton * reloadBtn = new QPushButton("重载配置文件");
    bottomLayout->addWidget(reloadBtn);
    bottomLayout->addStretch();
    QPushButton * saveBtn = new QPushButton("保存并应用");
    saveBtn->setMinimumWidth(120);
    bottomLayout->addWidget(saveBtn);
    mainLayout->addLayout(bottomLayout);

    connect(reloadBtn, &QPushButton::clicked, this, [this]() {
        reloadConfigFromDisk();
    });
    connect(saveBtn, &QPushButton::clicked, this, &SettingsWindow::saveConfig);
}

QListWidgetItem * SettingsWindow::createEditableLongPressItem(
    const QString & text
) const {
    QListWidgetItem * item = new QListWidgetItem(text);
    item->setFlags(item->flags() | Qt::ItemIsEditable);
    return item;
}

void SettingsWindow::loadConfig() {
    ConfigManager & config = ConfigManager::instance();
    const QSignalBlocker enabledBlocker(m_featureEnabledCheck);
    const QSignalBlocker hotkeyBlocker(m_hotkeyEdit);
    const QSignalBlocker thresholdBlocker(m_thresholdSpin);

    m_featureEnabledCheck->setChecked(config.isFeatureEnabled());
    m_hotkeyEdit->setHotkey(config.getHotkey(), config.getHotkeyNativeVk());
    m_thresholdSpin->setValue(config.getLongPressThresholdMs());
    m_singleClickEdit->setPlainText(config.getSingleClickText());
    m_longPressList->clear();
    for (const QString & item : config.getLongPressItems()) {
        m_longPressList->addItem(createEditableLongPressItem(item));
    }
}

void SettingsWindow::setFeatureEnabledChecked(bool isEnabled) {
    const QSignalBlocker blocker(m_featureEnabledCheck);
    m_featureEnabledCheck->setChecked(isEnabled);
}

bool SettingsWindow::reloadConfigFromDisk(bool shouldShowFeedback) {
    ConfigManager & config = ConfigManager::instance();
    if (!config.load()) {
        if (shouldShowFeedback) {
            QMessageBox::warning(
                this,
                "重载失败",
                "无法从配置文件重载设置，请检查配置文件是否存在且格式正确。"
            );
        }
        return false;
    }

    loadConfig();
    if (shouldShowFeedback) {
        QMessageBox::information(this, "成功", "已从配置文件重载设置。");
    }
    return true;
}

void SettingsWindow::saveConfig() {
    ConfigManager & config = ConfigManager::instance();

    config.setFeatureEnabled(m_featureEnabledCheck->isChecked());
    config.setHotkey(m_hotkeyEdit->keySequence(), m_hotkeyEdit->nativeVkCode());
    config.setLongPressThresholdMs(m_thresholdSpin->value());
    config.setSingleClickText(m_singleClickEdit->toPlainText());

    QStringList items;
    for (int i = 0; i < m_longPressList->count(); ++i) {
        items.append(m_longPressList->item(i)->text());
    }
    config.setLongPressItems(items);

    QMessageBox::information(this, "成功", "配置已保存并生效！");
}

void SettingsWindow::closeEvent(QCloseEvent * event) {
    event->ignore();
    hide();
}

void SettingsWindow::addListItem() {
    QListWidgetItem * item = createEditableLongPressItem("新条目 (双击编辑)");
    m_longPressList->addItem(item);
    m_longPressList->setCurrentItem(item);
    m_longPressList->editItem(item);
}

void SettingsWindow::removeListItem() {
    QListWidgetItem * item = m_longPressList->currentItem();
    if (item) {
        delete m_longPressList->takeItem(m_longPressList->row(item));
    }
}

void SettingsWindow::moveListItemUp() {
    int row = m_longPressList->currentRow();
    if (row > 0) {
        QListWidgetItem * item = m_longPressList->takeItem(row);
        m_longPressList->insertItem(row - 1, item);
        m_longPressList->setCurrentRow(row - 1);
    }
}

void SettingsWindow::moveListItemDown() {
    int row = m_longPressList->currentRow();
    if (row >= 0 && row < m_longPressList->count() - 1) {
        QListWidgetItem * item = m_longPressList->takeItem(row);
        m_longPressList->insertItem(row + 1, item);
        m_longPressList->setCurrentRow(row + 1);
    }
}
