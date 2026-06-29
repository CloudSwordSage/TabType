/*
 * @Time    : 2026/6/27 01:22:16
 * @Author  : 墨烟行(GitHub UserName: CloudSwordSage)
 * @File    : HotkeyLineEdit.hpp
 * @Desc    : 自定义热键输入框类，用于捕获和显示热键输入
 * @License : Apache License 2.0
 */
#pragma once

#include <QLineEdit>
#include <QKeySequence>
#include <windows.h>
#include <QMap>

class HotkeyLineEdit : public QLineEdit {
        Q_OBJECT

    public:
        explicit HotkeyLineEdit(QWidget * parent = nullptr);

        QKeySequence keySequence() const;
        void setKeySequence(const QKeySequence & seq);
        void setHotkey(const QKeySequence & seq, DWORD nativeVk);

        DWORD nativeVkCode() const {
            return m_nativeVk;
        }

    signals:
        void hotkeyChanged(const QKeySequence & seq, DWORD nativeVk);

    protected:
        void keyPressEvent(QKeyEvent * event) override;
        void keyReleaseEvent(QKeyEvent * event) override;
        void mouseDoubleClickEvent(QMouseEvent * event) override;

    private:
        void updateDisplay();
        void switchToManualMode();
        void switchToCaptureMode();
        bool parseManualInput(const QString & text);
        DWORD qtKeyToNativeVk(int qtKey) const;
        DWORD stringToNativeVk(const QString & keyName) const;

        QKeySequence m_seq;
        DWORD m_nativeVk = 0;
        Qt::KeyboardModifiers m_modifiers = Qt::NoModifier;
        int m_mainKey = 0;

        static QMap<QString, DWORD> s_strToVkMap;
        static void initStrToVkMap();
};
