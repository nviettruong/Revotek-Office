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
#ifndef CLICENSE_H
#define CLICENSE_H

#include <QDate>
#include <QJsonObject>
#include <QString>
#include <functional>

/* Dùng thử và giấy kích hoạt. Mọi việc ở lớp này làm trên máy, không gọi mạng. */
class CLicense
{
public:
    enum class State { NotStarted, Trial, TrialOver, Activated, KeyExpired };

    struct Status {
        State state = State::NotStarted;
        int daysUsed = 0;               // số ngày dùng thử đã qua
        int daysLeft = 0;
        QDate expires;                  // ngày cuối dùng được của key; không hợp lệ nếu key vĩnh viễn hoặc chưa có key
        int keyDaysLeft = 0;            // 0 là hôm nay ngày cuối; chỉ có nghĩa khi expires hợp lệ
        bool keyEndsWithin(int days) const { return expires.isValid() && keyDaysLeft <= days; }
        bool usable() const { return state == State::Trial || state == State::Activated; }
    };

    struct Env {
        QString dir;                    // nơi lưu giấy kích hoạt
        QString regPath;                // khóa registry lưu bản thứ hai của ngày dùng thử
        QString publicKey;              // khóa công khai, base64
        QString machineId;
        std::function<QDate()> today;
    };

    explicit CLicense(const Env &env);

    Status status();
    bool startTrial();
    // Kiểm rồi lưu giấy kích hoạt. Trả về chuỗi rỗng nếu được, hoặc lý do để báo cho khách.
    QString install(const QString &certificate);
    QString certificate() const;        // giấy đang lưu, để đổi lấy giấy mới sau khi gia hạn
    const QString &machineId() const { return m_env.machineId; }

    static QString normalizeKey(const QString &text);   // rỗng nếu gõ sai
    static QString formatKey(const QString &text);

private:
    enum class Check { Ok, Invalid, OtherMachine, Expired };
    struct Trial { QDate start, last; };

    Check check(const QString &certificate, const QDate &today, QDate *expiresOut = nullptr) const;
    QString certificatePath() const;
    Trial readTrial() const;
    bool writeTrial(const Trial &trial) const;

    Env m_env;
};

/* Gọi backend key. Hàm post chờ tới khi xong, nên chạy ở luồng phụ. */
namespace LicenseClient {
    struct Reply {
        enum Error { None, NoNetwork, ServerDown } error = ServerDown;
        int status = 0;
        QJsonObject body;
    };
    Reply post(const QString &server, const QString &path, const QJsonObject &data);
    QString machineId();
}

#endif // CLICENSE_H
