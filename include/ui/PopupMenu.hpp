/*
 * @Time    : 2026/6/26 23:19:03
 * @Author  : 墨烟行(GitHub UserName: CloudSwordSage)
 * @File    : PopupMenu.hpp
 * @Desc    : 自定义弹出菜单类，用于显示和选择列表项
 * @License : Apache License 2.0
 */
#pragma once

#include <QWidget>
#include <QListWidget>
#include <QStringList>

class PopupMenu : public QWidget {
        Q_OBJECT

    public:
        explicit PopupMenu(QWidget * parent = nullptr);
        ~PopupMenu() override = default;

        void showAtCursor(const QStringList & items);
        QString getSelectedText() const;

    public slots:
        void scrollUp();
        void scrollDown();

    private:
        QListWidget * m_listWidget;
};
