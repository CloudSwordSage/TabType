/*
 * @Time    : 2026/6/26 23:45:41
 * @Author  : 墨烟行(GitHub UserName: CloudSwordSage)
 * @File    : ClipboardInserter.cpp
 * @Desc    : 剪贴板插入器类，用于将文本插入到当前焦点窗口
 * @License : Apache License 2.0
 */
#include "core/ClipboardInserter.hpp"
#include <QGuiApplication>
#include <QClipboard>
#include <QMimeData>
#include <QTimer>
#include <QDebug>
#include <windows.h>
#include <vector>

void ClipboardInserter::insertText(const QString & text) {
    if (text.isEmpty())
        return;

    if (insertTextDirect(text)) {
        return;
    }

    insertTextViaClipboard(text);
}

static bool insertTextDirect(const QString & text) {
    if (text.length() > 1000)
        return false;

    std::wstring wstr = text.toStdWString();
    std::vector<INPUT> inputs;
    inputs.reserve(wstr.length() * 2);

    for (wchar_t wc : wstr) {
        INPUT down = {};
        down.type = INPUT_KEYBOARD;
        down.ki.wVk = 0;
        down.ki.wScan = wc;
        down.ki.dwFlags = KEYEVENTF_UNICODE;
        inputs.push_back(down);

        INPUT up = down;
        up.ki.dwFlags |= KEYEVENTF_KEYUP;
        inputs.push_back(up);
    }

    UINT sent = SendInput(
        static_cast<UINT>(inputs.size()),
        inputs.data(),
        sizeof(INPUT)
    );
    return sent == inputs.size();
}

static void insertTextViaClipboard(const QString & text) {
    QClipboard * clipboard = QGuiApplication::clipboard();

    const QMimeData * originalMimeData = clipboard->mimeData();
    QMimeData * backup = nullptr;
    if (originalMimeData) {
        backup = new QMimeData();
        for (const QString & format : originalMimeData->formats()) {
            if (!format.startsWith("application/x-qt-")) {
                backup->setData(format, originalMimeData->data(format));
            }
        }
    }

    if (!setClipboardTextWinAPI(text)) {
        if (backup)
            delete backup;
        return;
    }

    QTimer::singleShot(100, [backup, clipboard]() {
        simulatePaste();

        QTimer::singleShot(500, [backup, clipboard]() {
            if (backup) {
                clipboard->setMimeData(backup);
            } else {
                clipboard->clear();
            }
        });
    });
}

static bool setClipboardTextWinAPI(const QString & text) {
    if (!OpenClipboard(NULL))
        return false;
    EmptyClipboard();

    std::wstring wstr = text.toStdWString();
    size_t size = (wstr.length() + 1) * sizeof(wchar_t);
    HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, size);
    if (!hMem) {
        CloseClipboard();
        return false;
    }

    wchar_t * pMem = static_cast<wchar_t *>(GlobalLock(hMem));
    memcpy(pMem, wstr.c_str(), size);
    GlobalUnlock(hMem);

    if (!SetClipboardData(CF_UNICODETEXT, hMem)) {
        GlobalFree(hMem);
        CloseClipboard();
        return false;
    }
    CloseClipboard();
    return true;
}

static void simulatePaste() {
    std::vector<INPUT> inputs;

    bool ctrlWasDown = (GetAsyncKeyState(VK_CONTROL) & 0x8000) ||
                       (GetAsyncKeyState(VK_LCONTROL) & 0x8000) ||
                       (GetAsyncKeyState(VK_RCONTROL) & 0x8000);

    if (ctrlWasDown) {
        INPUT up = {};
        up.type = INPUT_KEYBOARD;
        up.ki.wVk = VK_LCONTROL;
        up.ki.wScan = MapVirtualKey(VK_LCONTROL, MAPVK_VK_TO_VSC);
        up.ki.dwFlags = KEYEVENTF_KEYUP;
        inputs.push_back(up);
    }

    INPUT downCtrl = {};
    downCtrl.type = INPUT_KEYBOARD;
    downCtrl.ki.wVk = VK_LCONTROL;
    downCtrl.ki.wScan = MapVirtualKey(VK_LCONTROL, MAPVK_VK_TO_VSC);
    inputs.push_back(downCtrl);

    INPUT downV = {};
    downV.type = INPUT_KEYBOARD;
    downV.ki.wVk = 'V';
    downV.ki.wScan = MapVirtualKey('V', MAPVK_VK_TO_VSC);
    inputs.push_back(downV);

    INPUT upV = downV;
    upV.ki.dwFlags = KEYEVENTF_KEYUP;
    inputs.push_back(upV);

    INPUT upCtrl = downCtrl;
    upCtrl.ki.dwFlags = KEYEVENTF_KEYUP;
    inputs.push_back(upCtrl);

    if (ctrlWasDown) {
        INPUT down = {};
        down.type = INPUT_KEYBOARD;
        down.ki.wVk = VK_LCONTROL;
        down.ki.wScan = MapVirtualKey(VK_LCONTROL, MAPVK_VK_TO_VSC);
        inputs.push_back(down);
    }

    SendInput(static_cast<UINT>(inputs.size()), inputs.data(), sizeof(INPUT));
}
