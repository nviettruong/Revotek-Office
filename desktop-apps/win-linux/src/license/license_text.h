/*
 * Copyright (C) Công ty TNHH Giải pháp và Dịch vụ Revotek, 2026
 *
 * Part of Revotek Office, a modified version of ONLYOFFICE Desktop Editors
 * (Copyright (C) Ascensio System SIA). Licensed under the GNU Affero General
 * Public License version 3: https://www.gnu.org/licenses/agpl-3.0.html
 * Distributed WITHOUT ANY WARRANTY.
 *
 * SPDX-License-Identifier: AGPL-3.0-only
 */
#ifndef LICENSE_TEXT_H
#define LICENSE_TEXT_H

#include <QString>

/* Chữ trên các màn hình kích hoạt, 6 ngôn ngữ. Câu tiếng Việt vừa là bản gốc vừa là khóa tra. */
namespace LicenseText {
    struct Lang { const char *code, *name, *font; };
    const int LANG_COUNT = 6;
    extern const Lang LANGS[LANG_COUNT];        // theo thứ tự hiện trên giao diện

    void setLanguage(const QString &locale);    // ngôn ngữ khác 6 thứ tiếng này: dùng tiếng Anh
    int language();
    QString text(const QString &vi);
}

#endif // LICENSE_TEXT_H
