/*
 * @Time    : 2026/6/26 23:45:24
 * @Author  : 墨烟行(GitHub UserName: CloudSwordSage)
 * @File    : ClipboardInserter.hpp
 * @Desc    : 剪贴板插入器类，用于将文本插入到剪贴板中
 * @License : Apache License 2.0
 */
#pragma once
#include <QString>

static bool insertTextDirect(const QString & text);
static void insertTextViaClipboard(const QString & text);
static bool setClipboardTextWinAPI(const QString & text);
static void simulatePaste();

class ClipboardInserter {
    public:
        static void insertText(const QString & text);

    private:
        static void simulatePaste();
};
