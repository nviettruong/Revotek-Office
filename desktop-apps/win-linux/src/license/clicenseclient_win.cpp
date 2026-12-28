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

#include "clicense.h"

#include <QCryptographicHash>
#include <QJsonDocument>
#include <QSettings>
#include <QUrl>
#include <QUuid>
#include <cstring>
#include <memory>
#include <Windows.h>
#include <winhttp.h>

namespace {
    struct CloseHttp { void operator()(HINTERNET h) const { WinHttpCloseHandle(h); } };
    typedef std::unique_ptr<void, CloseHttp> Http;
    const int MAX_REPLY = 64 * 1024;

    // Mã phần cứng (UUID) nhà sản xuất ghi trong mainboard. Rỗng nếu không có hoặc là mã mặc định dùng chung.
    QString boardUuid()
    {
        const DWORD provider = 'RSMB';
        const UINT size = GetSystemFirmwareTable(provider, 0, nullptr, 0);
        if (size <= 8)
            return QString();
        QByteArray buf(int(size), 0);
        if (GetSystemFirmwareTable(provider, 0, buf.data(), size) != size)
            return QString();

        const uchar *p = reinterpret_cast<const uchar*>(buf.constData()) + 8, *end = reinterpret_cast<const uchar*>(buf.constData()) + size;
        while (p + 4 <= end) {
            const uchar type = p[0], len = p[1];
            if (len < 4 || p + len > end)
                break;
            if (type == 1 && len >= 0x18) {
                const QByteArray raw(reinterpret_cast<const char*>(p + 8), 16);
                static const char *shared[] = { "00000000000000000000000000000000", "ffffffffffffffffffffffffffffffff",
                                                "00020003000400050006000700080009", "03000200040005000006000700080009" };
                for (const char *s : shared)
                    if (raw.toHex() == s)
                        return QString();
                return QString::fromLatin1(raw.toHex());
            }
            p += len;
            while (p + 1 < end && (p[0] || p[1]))       // bỏ qua phần chữ, kết thúc bằng hai byte 0
                ++p;
            p += 2;
        }
        return QString();
    }
}

QString LicenseClient::machineId()
{
    QString id = boardUuid();
    if (id.isEmpty())
        id = QSettings("HKEY_LOCAL_MACHINE\\SOFTWARE\\Microsoft\\Cryptography", QSettings::Registry64Format).value("MachineGuid").toString();
    if (id.isEmpty())
        return QString();
    return QString::fromLatin1(QCryptographicHash::hash("revotek-office:" + id.toLower().toUtf8(), QCryptographicHash::Sha256).toHex());
}

LicenseClient::Reply LicenseClient::post(const QString &server, const QString &path, const QJsonObject &data)
{
    Reply res;
    const QUrl url(server);
    const bool secure = url.scheme() == "https";
    // Không gửi key và thông tin khách qua kết nối không mã hóa, trừ máy chủ chạy thử trên chính máy này.
    if (!secure && url.host() != "127.0.0.1")
        return res;

    auto failed = [&res]() {
        const DWORD err = GetLastError();
        res.error = err == ERROR_WINHTTP_NAME_NOT_RESOLVED ? Reply::NoNetwork : Reply::ServerDown;
        return res;
    };
    Http session(WinHttpOpen(L"RevotekOffice", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0));
    if (!session)       // Windows 7 không có chế độ proxy tự động
        session.reset(WinHttpOpen(L"RevotekOffice", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0));
    if (!session)
        return failed();
    WinHttpSetTimeouts(session.get(), 8000, 8000, 15000, 20000);
    Http connection(WinHttpConnect(session.get(), url.host().toStdWString().c_str(), INTERNET_PORT(url.port(secure ? 443 : 80)), 0));
    if (!connection)
        return failed();
    Http request(WinHttpOpenRequest(connection.get(), L"POST", (url.path() + path).toStdWString().c_str(), nullptr, WINHTTP_NO_REFERER,
                                    WINHTTP_DEFAULT_ACCEPT_TYPES, secure ? WINHTTP_FLAG_SECURE : 0));
    if (!request)
        return failed();
    DWORD noRedirect = WINHTTP_DISABLE_REDIRECTS;
    WinHttpSetOption(request.get(), WINHTTP_OPTION_DISABLE_FEATURE, &noRedirect, sizeof(noRedirect));

    QByteArray body = QJsonDocument(data).toJson(QJsonDocument::Compact);
    if (!WinHttpSendRequest(request.get(), L"Content-Type: application/json\r\n", DWORD(-1), body.data(), body.size(), body.size(), 0) ||
            !WinHttpReceiveResponse(request.get(), nullptr))
        return failed();

    DWORD status = 0, size = sizeof(status);
    WinHttpQueryHeaders(request.get(), WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &status, &size, WINHTTP_NO_HEADER_INDEX);
    QByteArray reply;
    char chunk[4096];
    DWORD read = 0;
    do {
        if (!WinHttpReadData(request.get(), chunk, sizeof(chunk), &read))
            return failed();
        reply.append(chunk, int(read));
    } while (read && reply.size() <= MAX_REPLY);

    res.status = int(status);
    res.body = QJsonDocument::fromJson(reply).object();
    // Trang lỗi của proxy hay wifi đăng nhập không phải JSON của backend.
    res.error = res.body.contains("code") ? Reply::None : Reply::ServerDown;
    return res;
}
