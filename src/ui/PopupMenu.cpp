/*
 * @Time    : 2026/6/26 23:19:31
 * @Author  : 墨烟行(GitHub UserName: CloudSwordSage)
 * @File    : PopupMenu.cpp
 * @Desc    : 弹出菜单类，用于显示和隐藏菜单
 * @License : Apache License 2.0
 */
#include "ui/PopupMenu.hpp"
#include <QVBoxLayout>
#include <QCursor>
#include <QApplication>
#include <QScreen>

PopupMenu::PopupMenu(QWidget * parent) : QWidget(parent) {
    setWindowFlags(
        Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint
    );
    setAttribute(Qt::WA_ShowWithoutActivating);

    setFixedSize(250, 150);

    QVBoxLayout * layout = new QVBoxLayout(this);
    layout->setContentsMargins(2, 2, 2, 2);

    m_listWidget = new QListWidget();
    m_listWidget->setStyleSheet(R"(
        QListWidget {
            background-color: #2b2b2b;
            color: #ffffff;
            border: 1px solid #555555;
            border-radius: 4px;
            outline: none;
        }
        QListWidget::item {
            padding: 5px;
            border-radius: 2px;
        }
        QListWidget::item:selected {
            background-color: #0078d7;
            color: #ffffff;
        }
        QListWidget::item:hover {
            background-color: #3e3e3e;
        }
    )");

    layout->addWidget(m_listWidget);
}

void PopupMenu::showAtCursor(const QStringList & items) {
    m_listWidget->clear();
    m_listWidget->addItems(items);

    if (!items.isEmpty()) {
        m_listWidget->setCurrentRow(0);
    }

    QPoint cursorPos = QCursor::pos();
    QScreen * screen = QApplication::screenAt(cursorPos);
    if (!screen)
        screen = QApplication::primaryScreen();

    QRect screenGeom = screen->availableGeometry();

    int x = cursorPos.x() + 10;
    int y = cursorPos.y() + 10;

    if (x + width() > screenGeom.right()) {
        x = cursorPos.x() - width() - 10;
    }
    if (y + height() > screenGeom.bottom()) {
        y = cursorPos.y() - height() - 10;
    }

    move(x, y);
    show();
}

QString PopupMenu::getSelectedText() const {
    QListWidgetItem * item = m_listWidget->currentItem();
    return item ? item->text() : QString();
}

void PopupMenu::scrollUp() {
    int count = m_listWidget->count();
    if (count == 0)
        return;

    int currentRow = m_listWidget->currentRow();

    int newRow = (currentRow <= 0) ? (count - 1) : (currentRow - 1);

    m_listWidget->setCurrentRow(newRow);
    m_listWidget->scrollToItem(m_listWidget->currentItem());
}

void PopupMenu::scrollDown() {
    int count = m_listWidget->count();
    if (count == 0)
        return;

    int currentRow = m_listWidget->currentRow();

    int newRow = (currentRow >= count - 1) ? 0 : (currentRow + 1);

    m_listWidget->setCurrentRow(newRow);
    m_listWidget->scrollToItem(m_listWidget->currentItem());
}
