/*
 * @Time    : 2026/6/27 01:22:21
 * @Author  : 墨烟行(GitHub UserName: CloudSwordSage)
 * @File    : HotkeyLineEdit.cpp
 * @Desc    : 快捷键输入框类，用于输入和显示快捷键
 * @License : Apache License 2.0
 */
#include "ui/HotkeyLineEdit.hpp"
#include <QKeyEvent>
#include <QMouseEvent>
#include <QMessageBox>
#include <QDebug>

QMap<QString, DWORD> HotkeyLineEdit::s_strToVkMap;

void HotkeyLineEdit::initStrToVkMap() {
    if (!s_strToVkMap.isEmpty())
        return;

    for (int i = 0; i < 12; ++i) {
        s_strToVkMap[QString("F%1").arg(i + 1)] = VK_F1 + i;
    }

    s_strToVkMap["Tab"] = VK_TAB;
    s_strToVkMap["Space"] = VK_SPACE;
    s_strToVkMap["Enter"] = VK_RETURN;
    s_strToVkMap["Return"] = VK_RETURN;
    s_strToVkMap["Esc"] = VK_ESCAPE;
    s_strToVkMap["Escape"] = VK_ESCAPE;
    s_strToVkMap["Backspace"] = VK_BACK;
    s_strToVkMap["Delete"] = VK_DELETE;
    s_strToVkMap["Insert"] = VK_INSERT;
    s_strToVkMap["Home"] = VK_HOME;
    s_strToVkMap["End"] = VK_END;
    s_strToVkMap["PageUp"] = VK_PRIOR;
    s_strToVkMap["PageDown"] = VK_NEXT;

    s_strToVkMap["Up"] = VK_UP;
    s_strToVkMap["Down"] = VK_DOWN;
    s_strToVkMap["Left"] = VK_LEFT;
    s_strToVkMap["Right"] = VK_RIGHT;

    s_strToVkMap["`"] = VK_OEM_3;
    s_strToVkMap["~"] = VK_OEM_3;
    s_strToVkMap["-"] = VK_OEM_MINUS;
    s_strToVkMap["_"] = VK_OEM_MINUS;
    s_strToVkMap["="] = VK_OEM_PLUS;
    s_strToVkMap["+"] = VK_OEM_PLUS;
    s_strToVkMap["["] = VK_OEM_4;
    s_strToVkMap["]"] = VK_OEM_6;
    s_strToVkMap["\\"] = VK_OEM_5;
    s_strToVkMap[";"] = VK_OEM_1;
    s_strToVkMap["'"] = VK_OEM_7;
    s_strToVkMap[","] = VK_OEM_COMMA;
    s_strToVkMap["."] = VK_OEM_PERIOD;
    s_strToVkMap["/"] = VK_OEM_2;
}

HotkeyLineEdit::HotkeyLineEdit(QWidget * parent) : QLineEdit(parent) {
    initStrToVkMap();
    setAlignment(Qt::AlignCenter);
    setPlaceholderText("点击按下快捷键，或双击手动输入(如 Tab)");
    switchToCaptureMode();
}

QKeySequence HotkeyLineEdit::keySequence() const {
    return m_seq;
}

void HotkeyLineEdit::setKeySequence(const QKeySequence & seq) {
    setHotkey(seq, 0);
}

void HotkeyLineEdit::setHotkey(const QKeySequence & seq, DWORD nativeVk) {
    m_seq = seq;
    m_nativeVk = nativeVk;
    m_mainKey = 0;
    m_modifiers = Qt::NoModifier;

    if (!seq.isEmpty()) {
        QKeyCombination combo = seq[0];
        m_modifiers = combo.keyboardModifiers();
        m_mainKey = combo.key();
        if (m_nativeVk == 0) {
            m_nativeVk = qtKeyToNativeVk(m_mainKey);
        }
    }
    updateDisplay();
}

void HotkeyLineEdit::keyPressEvent(QKeyEvent * event) {
    if (isReadOnly()) {
        event->accept();

        int key = event->key();
        Qt::KeyboardModifiers mods = event->modifiers();

        if (key == Qt::Key_Control || key == Qt::Key_Alt ||
            key == Qt::Key_Shift || key == Qt::Key_Meta ||
            key == Qt::Key_AltGr) {
            return;
        }

        if (key == Qt::Key_Escape && mods == Qt::NoModifier) {
            m_seq = QKeySequence();
            m_nativeVk = 0;
            m_mainKey = 0;
            m_modifiers = Qt::NoModifier;
            updateDisplay();
            emit hotkeyChanged(m_seq, m_nativeVk);
            return;
        }

        m_modifiers = mods;
        m_mainKey = key;
        m_nativeVk = event->nativeVirtualKey();

        if (m_nativeVk == 0) {
            m_nativeVk = qtKeyToNativeVk(key);
        }

        m_seq = QKeySequence(m_mainKey | m_modifiers);
        updateDisplay();
        emit hotkeyChanged(m_seq, m_nativeVk);
    } else {
        if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
            if (parseManualInput(text())) {
                switchToCaptureMode();
            } else {
                QMessageBox::warning(
                    this,
                    "解析失败",
                    "无法识别的热键名称，请检查输入。\n例如: Tab, F1, "
                    "Ctrl+Alt+A, `"
                );
            }
            event->accept();
        } else if (event->key() == Qt::Key_Escape) {
            updateDisplay();
            switchToCaptureMode();
            event->accept();
        } else {
            QLineEdit::keyPressEvent(event);
        }
    }
}

void HotkeyLineEdit::keyReleaseEvent(QKeyEvent * event) {
    event->accept();
}

void HotkeyLineEdit::mouseDoubleClickEvent(QMouseEvent * event) {
    if (event->button() == Qt::LeftButton) {
        switchToManualMode();
        event->accept();
    } else {
        QLineEdit::mouseDoubleClickEvent(event);
    }
}

void HotkeyLineEdit::switchToManualMode() {
    setReadOnly(false);
    clear();
    setPlaceholderText("输入热键名称(如 Tab, F1)，按 Enter 确认");
    setFocus();
}

void HotkeyLineEdit::switchToCaptureMode() {
    setReadOnly(true);
    updateDisplay();
    setPlaceholderText("点击按下快捷键，或双击手动输入(如 Tab)");
}

bool HotkeyLineEdit::parseManualInput(const QString & text) {
    if (text.trimmed().isEmpty()) {
        m_seq = QKeySequence();
        m_nativeVk = 0;
        emit hotkeyChanged(m_seq, m_nativeVk);
        return true;
    }

    QKeySequence seq =
        QKeySequence::fromString(text, QKeySequence::PortableText);
    if (seq.isEmpty()) {
        seq = QKeySequence::fromString(text, QKeySequence::NativeText);
    }

    if (!seq.isEmpty()) {
        QKeyCombination combo = seq[0];
        m_modifiers = combo.keyboardModifiers();
        m_mainKey = combo.key();

        m_nativeVk = qtKeyToNativeVk(m_mainKey);

        if (m_nativeVk == 0 || m_mainKey == Qt::Key_unknown) {
            QStringList parts = text.split('+', Qt::SkipEmptyParts);
            if (!parts.isEmpty()) {
                QString mainKeyName = parts.last().trimmed();
                m_nativeVk = stringToNativeVk(mainKeyName);
            }
        }

        if (m_nativeVk != 0) {
            m_seq = seq;
            emit hotkeyChanged(m_seq, m_nativeVk);
            return true;
        }
    }

    DWORD vk = stringToNativeVk(text.trimmed());
    if (vk != 0) {
        m_nativeVk = vk;
        m_modifiers = Qt::NoModifier;
        m_mainKey = 0;
        m_seq = QKeySequence();

        emit hotkeyChanged(m_seq, m_nativeVk);
        return true;
    }

    return false;
}

void HotkeyLineEdit::updateDisplay() {
    if (m_seq.isEmpty() && m_nativeVk != 0) {
        QString displayName = "Unknown";
        for (auto it = s_strToVkMap.constBegin(); it != s_strToVkMap.constEnd();
             ++it) {
            if (it.value() == m_nativeVk) {
                displayName = it.key();
                break;
            }
        }
        setText(displayName);
    } else if (m_seq.isEmpty()) {
        setText("");
    } else {
        setText(m_seq.toString(QKeySequence::NativeText));
    }
}

DWORD HotkeyLineEdit::qtKeyToNativeVk(int qtKey) const {
    if (qtKey >= Qt::Key_A && qtKey <= Qt::Key_Z)
        return 'A' + (qtKey - Qt::Key_A);
    if (qtKey >= Qt::Key_0 && qtKey <= Qt::Key_9)
        return '0' + (qtKey - Qt::Key_9);

    switch (qtKey) {
        case Qt::Key_F1:
            return VK_F1;
        case Qt::Key_F2:
            return VK_F2;
        case Qt::Key_F3:
            return VK_F3;
        case Qt::Key_F4:
            return VK_F4;
        case Qt::Key_F5:
            return VK_F5;
        case Qt::Key_F6:
            return VK_F6;
        case Qt::Key_F7:
            return VK_F7;
        case Qt::Key_F8:
            return VK_F8;
        case Qt::Key_F9:
            return VK_F9;
        case Qt::Key_F10:
            return VK_F10;
        case Qt::Key_F11:
            return VK_F11;
        case Qt::Key_F12:
            return VK_F12;
        case Qt::Key_Space:
            return VK_SPACE;
        case Qt::Key_Return:
        case Qt::Key_Enter:
            return VK_RETURN;
        case Qt::Key_Escape:
            return VK_ESCAPE;
        case Qt::Key_Tab:
            return VK_TAB;
        case Qt::Key_Backspace:
            return VK_BACK;
        case Qt::Key_Delete:
            return VK_DELETE;
        case Qt::Key_Insert:
            return VK_INSERT;
        case Qt::Key_Home:
            return VK_HOME;
        case Qt::Key_End:
            return VK_END;
        case Qt::Key_PageUp:
            return VK_PRIOR;
        case Qt::Key_PageDown:
            return VK_NEXT;
        case Qt::Key_Up:
            return VK_UP;
        case Qt::Key_Down:
            return VK_DOWN;
        case Qt::Key_Left:
            return VK_LEFT;
        case Qt::Key_Right:
            return VK_RIGHT;
        case Qt::Key_QuoteLeft:
            return VK_OEM_3;
        case Qt::Key_Minus:
            return VK_OEM_MINUS;
        case Qt::Key_Equal:
            return VK_OEM_PLUS;
        case Qt::Key_BracketLeft:
            return VK_OEM_4;
        case Qt::Key_BracketRight:
            return VK_OEM_6;
        case Qt::Key_Backslash:
            return VK_OEM_5;
        case Qt::Key_Semicolon:
            return VK_OEM_1;
        case Qt::Key_Apostrophe:
            return VK_OEM_7;
        case Qt::Key_Comma:
            return VK_OEM_COMMA;
        case Qt::Key_Period:
            return VK_OEM_PERIOD;
        case Qt::Key_Slash:
            return VK_OEM_2;
        default:
            return 0;
    }
}

DWORD HotkeyLineEdit::stringToNativeVk(const QString & keyName) const {
    QString normalized = keyName.trimmed();
    for (auto it = s_strToVkMap.constBegin(); it != s_strToVkMap.constEnd();
         ++it) {
        if (it.key().compare(normalized, Qt::CaseInsensitive) == 0) {
            return it.value();
        }
    }
    return 0;
}
