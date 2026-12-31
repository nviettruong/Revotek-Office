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
#pragma execution_character_set("utf-8")

#include "cactivationdialog.h"
#include "license_config.h"
#include "license_text.h"
#include "../clangater.h"
#include "../cascapplicationmanagerwrapper.h"
#include "../defines.h"
#include "../utils.h"
#include "../platform_win/singleapplication.h"

#include <QJsonDocument>
#include <QThread>
#include <memory>

namespace {
    CLicense &license()
    {
        static CLicense obj({ Utils::getAppCommonPath() + "/license", QString("HKEY_CURRENT_USER\\Software\\%1\\License").arg(REG_GROUP_KEY),
                              REVOTEK_KEY_PUBLIC, LicenseClient::machineId(), [] { return QDate::currentDate(); } });
        return obj;
    }

    // Màn hình lúc khởi động chạy trước CLangater::init, nên tự đọc ngôn ngữ theo cùng thứ tự.
    QString startLanguage()
    {
        QString lang = QString::fromStdWString(InputArgs::argument_value(L"--keeplang"));
        if (lang.isEmpty())
            lang = QString::fromStdWString(InputArgs::argument_value(L"--lang"));
        if (lang.isEmpty()) {
            GET_REGISTRY_USER(user)
            lang = user.value("locale").toString();
        }
        if (lang.isEmpty()) {
            GET_REGISTRY_SYSTEM(system)
            lang = system.value("locale").toString();
        }
        return lang.isEmpty() ? QString(APP_DEFAULT_LOCALE) : lang;
    }

    // Key sắp hết hạn: hỏi máy chủ hạn mới ở luồng phụ, không chờ và không báo gì nếu chưa có mạng.
    void renewQuietly()
    {
        auto reply = std::make_shared<LicenseClient::Reply>();
        const QJsonObject data{ { "certificate", license().certificate() } };
        QThread *worker = QThread::create([reply, data] { *reply = LicenseClient::post(REVOTEK_KEY_SERVER, "/api/v1/refresh", data); });
        QObject::connect(worker, &QThread::finished, worker, &QObject::deleteLater);
        QObject::connect(worker, &QThread::finished, qApp, [reply] {
            if (reply->error == LicenseClient::Reply::None && reply->body["code"].toString() == "refreshed" &&
                    license().install(reply->body["certificate"].toString()).isEmpty())
                AscAppManager::sendCommandTo(SEND_TO_ALL_START_PAGE, "license:state", Activation::stateJson());
        });
        worker->start();
    }
}

bool Activation::ensure()
{
    const CLicense::Status st = license().status();
    if (st.state == CLicense::State::Activated && !st.keyEndsWithin(REVOTEK_RENEW_REMIND_DAYS)) {
        if (st.keyEndsWithin(REVOTEK_RENEW_DAYS))
            renewQuietly();
        return true;
    }
    if ((st.state == CLicense::State::Trial && st.daysUsed + 1 < REVOTEK_REMIND_FROM_DAY))
        return true;

    LicenseText::setLanguage(startLanguage());
    CActivationDialog dialog(license(), REVOTEK_KEY_SERVER);
    dialog.languageChanged = [](const QString &lang) {
        GET_REGISTRY_USER(user)
        user.setValue("locale", lang);
    };
    // Khách mở phần mềm lần nữa khi cửa sổ này đang hiện: đưa nó ra trước.
    QObject::connect(static_cast<SingleApplication*>(qApp), &SingleApplication::receivedMessage, &dialog, [&dialog] {
        dialog.raise();
        dialog.activateWindow();
    });
    dialog.checkRenewal(true);
    dialog.exec();
    return license().status().usable();
}

void Activation::openFromMenu(HWND owner)
{
    static bool opened = false;
    const CLicense::Status st = license().status();
    if (opened || (st.state == CLicense::State::Activated && !st.keyEndsWithin(REVOTEK_RENEW_DAYS)))
        return;
    opened = true;
    {
        LicenseText::setLanguage(CLangater::getCurrentLangCode());
        CActivationDialog dialog(license(), REVOTEK_KEY_SERVER, owner);
        dialog.languageChanged = [](const QString &lang) {      // trang mở đầu đổi theo và áp dụng cho cả phần mềm
            AscAppManager::sendCommandTo(SEND_TO_ALL_START_PAGE, "lang:set", lang);
        };
        EnableWindow(owner, FALSE);     // trang mở đầu là cửa sổ CEF, Qt không tự khóa được
        QObject::connect(&dialog, &QDialog::finished, [owner] { EnableWindow(owner, TRUE); });
        dialog.exec();
    }
    opened = false;
}

QString Activation::stateJson()
{
    const CLicense::Status st = license().status();
    return QString::fromUtf8(QJsonDocument(QJsonObject{ { "activated", st.state == CLicense::State::Activated }, { "daysLeft", st.daysLeft },
                                { "renew", st.state != CLicense::State::Trial && st.keyEndsWithin(REVOTEK_RENEW_DAYS) } }).toJson(QJsonDocument::Compact));
}
