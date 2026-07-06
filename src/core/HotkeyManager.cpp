/*
 * @Time    : 2026/6/26 23:45:48
 * @Author  : 墨烟行(GitHub UserName: CloudSwordSage)
 * @File    : HotkeyManager.cpp
 * @Desc    : 热键管理器类，用于监听和处理热键事件
 * @License : Apache License 2.0
 */
#include "core/HotkeyManager.hpp"
#include <QGuiApplication>
#include <QDebug>
#include <QMetaObject>
#include <QTimer>

HotkeyManager * HotkeyManager::s_instance = nullptr;

HotkeyManager::HotkeyManager(QObject * parent)
    : QObject(parent), m_hook(nullptr), m_mouseHook(nullptr), m_targetVk(0),
      m_targetModifiers(Qt::NoModifier), m_state(State::Idle) {
    s_instance = this;

    m_longPressTimer = new QTimer(this);
    m_longPressTimer->setSingleShot(true);
    m_longPressTimer->setInterval(400);

    connect(m_longPressTimer, &QTimer::timeout, this, [this]() {
        if (m_state == State::KeyDown) {
            m_state = State::LongPressing;
            QTimer::singleShot(0, this, [this]() { emit longPressStarted(); });
        }
    });

    m_hook = SetWindowsHookEx(
        WH_KEYBOARD_LL,
        lowLevelKeyboardProc,
        GetModuleHandle(NULL),
        0
    );
    m_mouseHook = SetWindowsHookEx(
        WH_MOUSE_LL,
        lowLevelMouseProc,
        GetModuleHandle(NULL),
        0
    );

    if (!m_hook || !m_mouseHook) {
        qWarning() << "Failed to install hooks. Error:" << GetLastError();
    }
}

void HotkeyManager::setLongPressThreshold(int ms) {
    if (ms > 0) {
        m_longPressTimer->setInterval(ms);
        qDebug() << "Long press threshold updated to:" << ms << "ms";
    }
}

HotkeyManager::~HotkeyManager() {
    if (m_hook)
        UnhookWindowsHookEx(m_hook);
    if (m_mouseHook)
        UnhookWindowsHookEx(m_mouseHook);
    if (s_instance == this)
        s_instance = nullptr;
}

void HotkeyManager::setHotkey(const QKeySequence & hotkey, DWORD nativeVk) {
    m_hotkey = hotkey;
    m_targetModifiers = Qt::NoModifier;
    m_targetVk = 0;
    m_state = State::Idle;
    m_longPressTimer->stop();

    if (hotkey.isEmpty())
        return;

    QKeyCombination combo = hotkey[0];
    m_targetModifiers = combo.keyboardModifiers();
    m_targetVk = nativeVk;
}

LRESULT CALLBACK
HotkeyManager::lowLevelKeyboardProc(int nCode, WPARAM wParam, LPARAM lParam) {
    if (nCode == HC_ACTION && s_instance) {
        KBDLLHOOKSTRUCT * pKeyboard =
            reinterpret_cast<KBDLLHOOKSTRUCT *>(lParam);

        if (pKeyboard->flags & (LLKHF_INJECTED | LLKHF_LOWER_IL_INJECTED)) {
            return CallNextHookEx(s_instance->m_hook, nCode, wParam, lParam);
        }

        DWORD vkCode = pKeyboard->vkCode;
        bool isKeyDown = (wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN);
        bool isKeyUp = (wParam == WM_KEYUP || wParam == WM_SYSKEYUP);

        bool isModifier = false;
        if (vkCode == VK_CONTROL || vkCode == VK_LCONTROL ||
            vkCode == VK_RCONTROL) {
            if (isKeyDown)
                s_instance->m_currentModifiers |= Qt::ControlModifier;
            else if (isKeyUp)
                s_instance->m_currentModifiers &= ~Qt::ControlModifier;
            isModifier = true;
        } else if (
            vkCode == VK_MENU || vkCode == VK_LMENU || vkCode == VK_RMENU
        ) {
            if (isKeyDown)
                s_instance->m_currentModifiers |= Qt::AltModifier;
            else if (isKeyUp)
                s_instance->m_currentModifiers &= ~Qt::AltModifier;
            isModifier = true;
        } else if (
            vkCode == VK_SHIFT || vkCode == VK_LSHIFT || vkCode == VK_RSHIFT
        ) {
            if (isKeyDown)
                s_instance->m_currentModifiers |= Qt::ShiftModifier;
            else if (isKeyUp)
                s_instance->m_currentModifiers &= ~Qt::ShiftModifier;
            isModifier = true;
        }

        if (isModifier && isKeyUp && s_instance->m_state != State::Idle) {
            s_instance->m_state = State::Idle;
            s_instance->m_longPressTimer->stop();
            QTimer::singleShot(0, s_instance, [instance = s_instance]() {
                emit instance->canceled();
            });
        }

        if (vkCode == s_instance->m_targetVk && s_instance->m_targetVk != 0) {
            if (isKeyDown) {
                if (s_instance->m_state == State::Idle) {
                    if (s_instance->areModifiersMatched()) {
                        s_instance->onKeyPressed(vkCode);
                        return 1;
                    }
                } else {
                    return 1;
                }
            } else if (isKeyUp) {
                if (s_instance->m_state != State::Idle) {
                    s_instance->onKeyReleased(vkCode);
                    return 1;
                }
            }
        }
    }
    return CallNextHookEx(
        s_instance ? s_instance->m_hook : NULL,
        nCode,
        wParam,
        lParam
    );
}

LRESULT CALLBACK
HotkeyManager::lowLevelMouseProc(int nCode, WPARAM wParam, LPARAM lParam) {
    if (nCode == HC_ACTION && s_instance) {
        MSLLHOOKSTRUCT * pMouse = reinterpret_cast<MSLLHOOKSTRUCT *>(lParam);

        if (pMouse->flags & LLMHF_INJECTED) {
            return CallNextHookEx(
                s_instance->m_mouseHook,
                nCode,
                wParam,
                lParam
            );
        }

        if (s_instance->m_state != State::Idle &&
            (wParam == WM_LBUTTONDOWN || wParam == WM_RBUTTONDOWN ||
             wParam == WM_MBUTTONDOWN)) {
            s_instance->m_state = State::Idle;
            s_instance->m_longPressTimer->stop();
            QTimer::singleShot(0, s_instance, [instance = s_instance]() {
                emit instance->canceled();
            });
        }

        if (s_instance->m_state == State::LongPressing &&
            wParam == WM_MOUSEWHEEL) {
            short delta = HIWORD(pMouse->mouseData);

            if (delta > 0) {
                QMetaObject::invokeMethod(
                    s_instance,
                    [instance = s_instance]() {
                        emit instance->wheelScrolledUp();
                    },
                    Qt::QueuedConnection
                );
            } else if (delta < 0) {
                QMetaObject::invokeMethod(
                    s_instance,
                    [instance = s_instance]() {
                        emit instance->wheelScrolledDown();
                    },
                    Qt::QueuedConnection
                );
            }
            return 1;
        }
    }
    return CallNextHookEx(
        s_instance ? s_instance->m_mouseHook : NULL,
        nCode,
        wParam,
        lParam
    );
}

void HotkeyManager::onKeyPressed(DWORD vkCode) {
    if (vkCode == m_targetVk && m_targetVk != 0) {
        if (m_state == State::Idle) {
            m_state = State::KeyDown;
            m_longPressTimer->start();
        }
    }
}

void HotkeyManager::onKeyReleased(DWORD vkCode) {
    if (vkCode == m_targetVk) {
        if (m_state == State::KeyDown) {
            m_longPressTimer->stop();
            m_state = State::Idle;
            QTimer::singleShot(0, this, [this]() {
                emit singleClickTriggered();
            });
        } else if (m_state == State::LongPressing) {
            m_state = State::Idle;
            QTimer::singleShot(0, this, [this]() { emit longPressFinished(); });
        }
    }
}

bool HotkeyManager::areModifiersMatched() const {
    return m_currentModifiers == m_targetModifiers;
}
