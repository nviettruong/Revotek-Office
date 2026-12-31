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
#include "license_config.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QSaveFile>
#include <QSettings>
#include <memory>
#include <openssl/evp.h>

namespace {
    const char ALPHABET[] = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";     // không có I, O, 0, 1
    const int KEY_LENGTH = 25;

    bool decode(const QByteArray &text, QByteArray &out)
    {
        auto res = QByteArray::fromBase64Encoding(text, QByteArray::Base64UrlEncoding | QByteArray::OmitTrailingEquals |
                                                            QByteArray::AbortOnBase64DecodingErrors);
        out = res.decoded;
        return res.decodingStatus == QByteArray::Base64DecodingStatus::Ok && !out.isEmpty();
    }

    bool verifySignature(const QString &publicKey, const QByteArray &data, const QByteArray &signature)
    {
        // Khóa Ed25519 dạng SPKI: 12 byte đầu cố định, 32 byte cuối là khóa.
        const QByteArray raw = QByteArray::fromBase64(publicKey.toLatin1()).right(32);
        if (raw.size() != 32 || signature.size() != 64)
            return false;
        std::unique_ptr<EVP_PKEY, decltype(&EVP_PKEY_free)> key(
            EVP_PKEY_new_raw_public_key(EVP_PKEY_ED25519, nullptr, reinterpret_cast<const uchar*>(raw.constData()), 32), EVP_PKEY_free);
        std::unique_ptr<EVP_MD_CTX, decltype(&EVP_MD_CTX_free)> ctx(EVP_MD_CTX_new(), EVP_MD_CTX_free);
        return key && ctx && EVP_DigestVerifyInit(ctx.get(), nullptr, nullptr, nullptr, key.get()) == 1 &&
               EVP_DigestVerify(ctx.get(), reinterpret_cast<const uchar*>(signature.constData()), signature.size(),
                                reinterpret_cast<const uchar*>(data.constData()), data.size()) == 1;
    }

    QString onlyKeyChars(const QString &text)
    {
        QString code;
        for (const QChar c : text) {
            const char u = c.toUpper().toLatin1();
            if ((u >= 'A' && u <= 'Z') || (u >= '0' && u <= '9'))
                code += QLatin1Char(u);
        }
        return code;
    }
}

CLicense::CLicense(const Env &env) : m_env(env) {}

CLicense::Check CLicense::check(const QString &certificate, const QDate &today, QDate *expiresOut) const
{
    const QList<QByteArray> parts = certificate.trimmed().toUtf8().split('.');
    QByteArray json, signature;
    if (parts.size() != 2 || !decode(parts[0], json) || !decode(parts[1], signature) || !verifySignature(m_env.publicKey, parts[0], signature))
        return Check::Invalid;

    const QJsonObject data = QJsonDocument::fromJson(json).object();
    const QDate issued = QDate::fromString(data["issued"].toString(), Qt::ISODate);
    if (data["v"].toInt() != 1 || data["product"].toString() != "revotek-office" || !issued.isValid())
        return Check::Invalid;
    if (m_env.machineId.isEmpty() || data["machine"].toString() != m_env.machineId)
        return Check::OtherMachine;
    if (!data["expires"].isNull()) {
        const QDate expires = QDate::fromString(data["expires"].toString(), Qt::ISODate);
        if (expiresOut)
            *expiresOut = expires;
        // Chỉnh đồng hồ về trước ngày cấp cũng không kéo dài được hạn.
        if (!expires.isValid() || qMax(today, issued) > expires)
            return Check::Expired;
    }
    return Check::Ok;
}

CLicense::Status CLicense::status()
{
    const QDate now = m_env.today();
    Trial trial = readTrial();
    // Đồng hồ bị chỉnh lùi thì tính theo lần mở muộn nhất đã ghi.
    const QDate today = trial.last.isValid() ? qMax(now, trial.last) : now;

    Status res;
    if (trial.start.isValid()) {
        if (today != trial.last)
            writeTrial({ trial.start, today });
        res.daysUsed = int(trial.start.daysTo(today));
        res.daysLeft = qMax(0, REVOTEK_TRIAL_DAYS - res.daysUsed);
        res.state = res.daysLeft > 0 ? State::Trial : State::TrialOver;
    }

    const QString saved = certificate();
    if (!saved.isEmpty()) {
        const Check found = check(saved, today, &res.expires);
        res.keyDaysLeft = res.expires.isValid() ? int(today.daysTo(res.expires)) : 0;
        if (found == Check::Ok)
            res.state = State::Activated;
        else if (found == Check::Expired && res.state != State::Trial)
            res.state = State::KeyExpired;
    }
    return res;
}

bool CLicense::startTrial()
{
    if (readTrial().start.isValid())
        return true;
    return writeTrial({ m_env.today(), m_env.today() });
}

QString CLicense::install(const QString &certificate)
{
    const QDate now = m_env.today();
    switch (check(certificate, now)) {
    case Check::Invalid:      return "File kích hoạt không hợp lệ";
    case Check::OtherMachine: return "File kích hoạt này dành cho máy khác";
    case Check::Expired:      return "Key đã hết hạn";
    case Check::Ok:           break;
    }
    const QByteArray data = certificate.trimmed().toUtf8();
    QSaveFile f(certificatePath());
    if (!QDir().mkpath(m_env.dir) || !f.open(QIODevice::WriteOnly) || f.write(data) != data.size() || !f.commit())
        return "Không lưu được vào máy này";
    // Máy chủ vừa xác nhận, nên bỏ mốc thời gian sai do đồng hồ từng bị chỉnh tới tương lai.
    Trial trial = readTrial();
    if (trial.start.isValid() && trial.last > now)
        writeTrial({ qMin(trial.start, now), now });
    return QString();
}

QString CLicense::certificate() const
{
    QFile f(certificatePath());
    return f.open(QIODevice::ReadOnly) ? QString::fromUtf8(f.read(8192)) : QString();
}

QString CLicense::certificatePath() const { return m_env.dir + "/kich-hoat.lic"; }

// Ngày dùng thử lưu hai nơi. Lấy ngày bắt đầu sớm nhất và lần mở muộn nhất.
CLicense::Trial CLicense::readTrial() const
{
    Trial res;
    auto merge = [&res](const QString &text) {
        const QDate start = QDate::fromString(text.section('|', 0, 0), Qt::ISODate), last = QDate::fromString(text.section('|', 1, 1).trimmed(), Qt::ISODate);
        if (!start.isValid() || !last.isValid())
            return;
        res.start = res.start.isValid() ? qMin(res.start, start) : start;
        res.last = res.last.isValid() ? qMax(res.last, last) : last;
    };
    merge(QSettings(m_env.regPath, QSettings::NativeFormat).value("trial").toString());
    QFile f(m_env.dir + "/dung-thu.dat");
    if (f.open(QIODevice::ReadOnly))
        merge(QString::fromLatin1(f.read(64)));
    return res;
}

bool CLicense::writeTrial(const Trial &trial) const
{
    const QString text = trial.start.toString(Qt::ISODate) + '|' + trial.last.toString(Qt::ISODate);
    QSettings reg(m_env.regPath, QSettings::NativeFormat);
    reg.setValue("trial", text);
    reg.sync();
    QSaveFile f(m_env.dir + "/dung-thu.dat");
    const bool saved = QDir().mkpath(m_env.dir) && f.open(QIODevice::WriteOnly) && f.write(text.toLatin1()) > 0 && f.commit();
    return saved || reg.status() == QSettings::NoError;
}

QString CLicense::normalizeKey(const QString &text)
{
    const QString code = onlyKeyChars(text);
    if (code.size() != KEY_LENGTH)
        return QString();
    for (const QChar c : code)
        if (!QString::fromLatin1(ALPHABET).contains(c))
            return QString();
    const QByteArray hash = QCryptographicHash::hash(code.left(KEY_LENGTH - 1).toLatin1(), QCryptographicHash::Sha256);
    return code.at(KEY_LENGTH - 1) == QLatin1Char(ALPHABET[uchar(hash.at(0)) % 32]) ? code : QString();
}

QString CLicense::formatKey(const QString &text)
{
    const QString code = onlyKeyChars(text).left(KEY_LENGTH);
    QString res;
    for (int i = 0; i < code.size(); ++i) {
        if (i && i % 5 == 0)
            res += '-';
        res += code.at(i);
    }
    return res;
}
