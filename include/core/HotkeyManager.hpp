/*
 * @Time    : 2026/6/26 23:45:32
 * @Author  : 墨烟行(GitHub UserName: CloudSwordSage)
 * @File    : HotkeyManager.hpp
 * @Desc    : 热键管理器类，用于监听和触发热键事件
 * @License : Apache License 2.0
 */
#pragma once

#include <QObject>
#include <QKeySequence>
#include <QTimer>
#include <windows.h>

class HotkeyManager : public QObject {
        Q_OBJECT

    public:
        explicit HotkeyManager(QObject * parent = nullptr);
        ~HotkeyManager() override;

        void setHotkey(const QKeySequence & hotkey, DWORD nativeVk = 0);

        void setLongPressThreshold(int ms);

    signals:
        void singleClickTriggered();
        void longPressStarted();
        void longPressFinished();
        void canceled();
        void wheelScrolledUp();
        void wheelScrolledDown();

    private:
        static LRESULT CALLBACK
        lowLevelKeyboardProc(int nCode, WPARAM wParam, LPARAM lParam);
        static LRESULT CALLBACK
        lowLevelMouseProc(int nCode, WPARAM wParam, LPARAM lParam);

        void onKeyPressed(DWORD vkCode);
        void onKeyReleased(DWORD vkCode);
        bool areModifiersMatched() const;

        static HotkeyManager * s_instance;

        HHOOK m_hook;
        HHOOK m_mouseHook;

        QKeySequence m_hotkey;
        DWORD m_targetVk;
        Qt::KeyboardModifiers m_targetModifiers;
        Qt::KeyboardModifiers m_currentModifiers = Qt::NoModifier;

        enum class State { Idle, KeyDown, LongPressing };
        State m_state;

        QTimer * m_longPressTimer;
};
