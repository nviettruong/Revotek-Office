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
#ifndef CACTIVATIONDIALOG_H
#define CACTIVATIONDIALOG_H

#include "clicense.h"

#include <QDialog>
#include <QMap>
#include <Windows.h>

class QCheckBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QStackedWidget;
class QVBoxLayout;

/* Các màn hình dùng thử, đăng ký, nhập key. */
class CActivationDialog : public QDialog
{
    Q_OBJECT
public:
    enum Screen { Welcome, Register, Sent, Key, Offline, Done, TrialStarted, Home, ScreenCount };

    CActivationDialog(CLicense &license, const QString &server, HWND owner = nullptr, double scale = 0);   // scale 0: theo màn hình
    void go(Screen screen);
    Screen firstScreen();
    void changeLanguage(const QString &locale);
    void checkRenewal(bool automatic);      // hỏi máy chủ hạn mới; đã gia hạn thì dùng tiếp ngay, không cần nhập lại key
    std::function<void(const QString&)> languageChanged;    // báo khi khách đổi ngôn ngữ ở đây

private:
    void build();
    QVBoxLayout *addPage(Screen screen, const QString &title, const QString &text, QLabel **titleOut = nullptr, QLabel **textOut = nullptr);
    QPushButton *button(const QString &text, const char *kind, std::function<void()> action);
    QPushButton *choice(const QString &text, const QString &note, bool primary, std::function<void()> action);
    void addRow(QVBoxLayout *page, std::initializer_list<QWidget*> left, QWidget *right = nullptr);
    int px(double value) const { return qRound(value * m_scale); }
    void post(const QString &path, const QJsonObject &data, std::function<void(const LicenseClient::Reply&)> then);
    void submitForm();
    void activateKey();
    void importFile();
    void startTrial();
    void openInfo(QLabel *alert);
    void openRenewal();
    void showKeyError(const QString &text, const QString &help);
    static QString networkError(LicenseClient::Reply::Error error);

    CLicense &m_license;
    QString m_server;
    HWND m_owner = nullptr;
    QWidget *m_body = nullptr;
    double m_scale = 1;
    bool m_busy = false, m_renewed = false;
    QStackedWidget *m_pages;
    QMap<QString, QLineEdit*> m_fields;
    QMap<QString, QLabel*> m_errors;
    QCheckBox *m_consent, *m_marketing;
    QLineEdit *m_key;
    QPushButton *m_submit, *m_activate, *m_later, *m_check = nullptr, *m_renew = nullptr;
    QLabel *m_welcomeError, *m_formError, *m_sentText, *m_keyError, *m_offlineError, *m_homeTitle, *m_homeText, *m_homeError, *m_homeNote, *m_doneTitle, *m_doneText;
    QWidget *m_homeBar;
};

/* Nối các màn hình trên với ứng dụng. */
namespace Activation {
    bool ensure();                  // gọi lúc khởi động; false thì phải thoát
    void openFromMenu(HWND owner);
    QString stateJson();            // cho trang mở đầu
}

#endif // CACTIVATIONDIALOG_H
