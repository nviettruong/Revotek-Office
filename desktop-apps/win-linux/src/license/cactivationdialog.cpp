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

#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QFile>
#include <QFileDialog>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QPushButton>
#include <QRegularExpression>
#include <QScreen>
#include <QStackedWidget>
#include <QThread>
#include <QTimer>
#include <QVBoxLayout>
#include <QWindow>
#include <memory>

namespace {
    const int WIDTH = 760, HEIGHT = 652;

    /* 30 vạch, mỗi vạch một ngày; ngày đã qua màu xám. */
    class DayBar : public QWidget
    {
    public:
        DayBar(double scale) : m_scale(scale) { setFixedHeight(qRound(36 * scale)); setAttribute(Qt::WA_StyledBackground, false); }
        void setUsed(int used) { m_used = used; update(); }
    protected:
        void paintEvent(QPaintEvent*) override
        {
            QPainter p(this);
            p.setRenderHint(QPainter::Antialiasing);
            p.setPen(Qt::NoPen);
            const double gap = 4 * m_scale, w = (width() - gap * (REVOTEK_TRIAL_DAYS - 1)) / REVOTEK_TRIAL_DAYS;
            for (int i = 0; i < REVOTEK_TRIAL_DAYS; ++i) {
                p.setBrush(QColor(i < m_used ? "#c3ccd4" : "#2f6b45"));
                p.drawRoundedRect(QRectF(i * (w + gap), 0, w, height()), 2 * m_scale, 2 * m_scale);
            }
        }
    private:
        double m_scale;
        int m_used = 0;
    };

    /* Thu nhỏ cửa sổ khi màn hình không đủ chỗ. */
    double windowScale(const QScreen *screen)
    {
        const QRect area = screen->availableGeometry();
        double dpi = 1;
        typedef HRESULT (WINAPI *GetDpi)(HMONITOR, int, UINT*, UINT*);
        if (HMODULE lib = LoadLibraryW(L"shcore.dll")) {
            UINT x = 96, y = 96;
            const POINT center = { area.center().x(), area.center().y() };
            auto getDpi = reinterpret_cast<GetDpi>(GetProcAddress(lib, "GetDpiForMonitor"));
            if (getDpi && SUCCEEDED(getDpi(MonitorFromPoint(center, MONITOR_DEFAULTTONEAREST), 0, &x, &y)))
                dpi = x / 96.0;
            FreeLibrary(lib);
        }
        return qMin(dpi, qMin(area.width() / double(WIDTH + 20), area.height() / double(HEIGHT + 45)));
    }

    // Kích thước trong mẫu tính theo màn hình 100%; đổi mọi "Npx" theo tỷ lệ thật.
    QString scaled(QString css, double scale)
    {
        static const QRegularExpression re("(\\d+)px");
        QString res;
        int pos = 0;
        for (auto it = re.globalMatch(css); it.hasNext();) {
            const auto m = it.next();
            const int v = m.captured(1).toInt();
            res += css.mid(pos, m.capturedStart() - pos) + QString::number(v ? qMax(1, qRound(v * scale)) : 0) + "px";
            pos = m.capturedEnd();
        }
        return res + css.mid(pos);
    }

    const char STYLE[] = R"(
        * { font-family: '@FONT'; font-size: 15px; color: #17212b; background: transparent; border: 0; margin: 0; padding: 0; }
        CActivationDialog { background: #f5f7f9; }
        QFrame#top { background: #ffffff; border-bottom: 1px solid #d8dfe5; }
        QLabel[kind="support"], QLabel[kind="small"] { font-size: 13px; color: #51606e; }
        QLabel[kind="title"] { font-size: 28px; font-weight: 600; }
        QLabel[kind="text"] { color: #51606e; }
        QLabel[kind="label"] { font-size: 14px; font-weight: 600; }
        QLabel[kind="error"] { font-size: 13px; color: #a8261c; }
        QLabel[kind="alert"] { font-size: 14px; background: #fbecea; border-radius: 6px; padding: 14px 16px; }
        QLabel[kind="code"] { font-family: Consolas; font-size: 16px; background: #ffffff; border: 1px solid #b9c4ce; border-radius: 6px; padding: 12px 14px; }
        QLineEdit { background: #ffffff; border: 1px solid #7b8894; border-radius: 6px; padding: 0 12px; height: 42px; min-height: 42px; max-height: 42px; selection-background-color: #2f6b45; selection-color: #ffffff; }
        QLineEdit:focus { border: 2px solid #2f6b45; padding: 0 11px; height: 40px; min-height: 40px; max-height: 40px; }
        QLineEdit#key { font-family: Consolas; font-size: 20px; height: 54px; min-height: 54px; max-height: 54px; }
        QLineEdit#key:focus { height: 52px; min-height: 52px; max-height: 52px; }
        QPushButton { font-weight: 600; border-radius: 6px; height: 42px; min-height: 42px; max-height: 42px; padding: 0 22px; border: 1px solid #b9c4ce; background: #ffffff; }
        QPushButton:hover { background: #eef2f5; }
        QPushButton:focus { border: 2px solid #17212b; height: 40px; min-height: 40px; max-height: 40px; padding: 0 21px; }
        QPushButton[kind="primary"] { background: #2f6b45; color: #ffffff; border-color: #2f6b45; }
        QPushButton[kind="primary"]:hover { background: #285c3b; }
        QPushButton[kind="primary"]:focus { border-color: #17212b; }
        QPushButton[kind="primary"]:disabled { background: #b9c4ce; border-color: #b9c4ce; color: #51606e; }
        QPushButton[kind="link"] { background: transparent; border: 1px solid transparent; color: #2f6b45; padding: 0 8px; }
        QPushButton[kind="link"]:hover { background: #e4ebe7; }
        QPushButton[kind="link"]:focus { border: 2px solid #2f6b45; padding: 0 7px; }
        QPushButton[kind="link"]:disabled { color: #51606e; }
        QPushButton[kind="linkLeft"] { background: transparent; border: 0; color: #2f6b45; padding: 0; height: 44px; min-height: 44px; max-height: 44px; }
        QPushButton[kind="linkLeft"]:hover, QPushButton[kind="linkLeft"]:focus { text-decoration: underline; border: 0; padding: 0; height: 44px; min-height: 44px; max-height: 44px; }
        QPushButton[kind="linkLeft"]:disabled { color: #51606e; }
        QPushButton[kind="choice"], QPushButton[kind="choiceMain"] { height: 84px; min-height: 84px; max-height: 84px; padding: 0; }
        QPushButton[kind="choice"]:focus, QPushButton[kind="choiceMain"]:focus { height: 82px; min-height: 82px; max-height: 82px; }
        QPushButton[kind="choiceMain"] { background: #2f6b45; border-color: #2f6b45; }
        QPushButton[kind="choiceMain"]:hover { background: #285c3b; }
        QPushButton[kind="choiceMain"]:focus { border-color: #17212b; }
        QLabel[kind="choiceTitle"] { font-size: 17px; font-weight: 600; }
        QLabel[kind="choiceNote"] { font-size: 14px; color: #51606e; }
        QLabel[kind="choiceTitleMain"] { font-size: 17px; font-weight: 600; color: #ffffff; }
        QLabel[kind="choiceNoteMain"] { font-size: 14px; color: #e4f0e8; }
        QCheckBox { font-size: 14px; spacing: 10px; }
        QCheckBox::indicator { width: 16px; height: 16px; border: 1px solid #7b8894; border-radius: 3px; background: #ffffff; }
        QCheckBox::indicator:focus { border: 2px solid #17212b; width: 14px; height: 14px; }
        QCheckBox::indicator:checked { background: #2f6b45; border-color: #2f6b45; image: url(:/license/check.svg); }
        QPushButton[kind="lang"], QPushButton[kind="langOn"] { font-size: 13px; font-weight: 400; color: #51606e; background: transparent; border: 0; border-radius: 4px; padding: 0 8px; height: 26px; min-height: 26px; max-height: 26px; }
        QPushButton[kind="lang"]:hover { background: #eef2f5; color: #17212b; }
        QPushButton[kind="lang"]:focus, QPushButton[kind="langOn"]:focus { border: 1px solid #2f6b45; padding: 0 7px; height: 24px; min-height: 24px; max-height: 24px; }
        QPushButton[kind="langOn"] { background: #e4ebe7; color: #17212b; font-weight: 600; }
        QFrame#again { border-top: 1px solid #b9c4ce; border-bottom: 1px solid #b9c4ce; }
    )";

    QLabel *label(const QString &text, const char *kind)
    {
        QLabel *l = new QLabel(text);
        l->setProperty("kind", kind);
        l->setWordWrap(true);
        return l;
    }

    const QString SUPPORT = REVOTEK_SUPPORT_PHONE;

    QString L(const QString &vi) { return LicenseText::text(vi); }

    // Máy chủ trả câu tiếng Việt; ngôn ngữ khác thì lấy câu theo mã lỗi.
    QString serverText(const QJsonObject &body)
    {
        const QString code = body["code"].toString();
        if (LicenseText::language() == 0)
            return body["message"].toString();
        if (code == "seats_full")
            return L("Key đã kích hoạt quá số lượng máy cho phép (%1/%2)").arg(body["used"].toInt()).arg(body["seats"].toInt());
        return L(code == "key_invalid" ? "Key không đúng"
                 : code == "key_locked" ? "Key đã bị khóa"
                 : code == "key_expired" ? "Key đã hết hạn"
                 : code == "invalid_machine" ? "Mã máy không đúng."
                 : code == "too_many" ? "Bạn thao tác quá nhiều lần. Hãy thử lại sau."
                 : code == "mail_failed" ? "Chưa gửi được email. Hãy bấm gửi lại sau ít phút."
                 : "Có lỗi khi xử lý yêu cầu.");
    }

    QString fieldText(const QString &id, const QString &message)
    {
        if (LicenseText::language() == 0)
            return message;
        return L(id == "name" ? "Điền tên người dùng."
                 : id == "company" ? "Điền tên công ty."
                 : id == "email" ? "Email chưa đúng, ví dụ ten@congty.vn."
                 : id == "phone" ? "Số điện thoại chưa đúng."
                 : id == "consent" ? "Cần đồng ý xử lý thông tin để nhận key."
                 : "Có lỗi khi xử lý yêu cầu.");
    }
}

CActivationDialog::CActivationDialog(CLicense &license, const QString &server, HWND owner, double scale)
    : QDialog(nullptr, Qt::Dialog | Qt::WindowTitleHint | Qt::WindowSystemMenuHint | Qt::WindowCloseButtonHint)
    , m_license(license), m_server(server), m_owner(owner)
{
    QScreen *screen = nullptr;
    if (owner) {
        RECT r;
        GetWindowRect(owner, &r);
        screen = QGuiApplication::screenAt(QPoint((r.left + r.right) / 2, (r.top + r.bottom) / 2));
    }
    if (!screen)
        screen = QGuiApplication::primaryScreen();
    m_scale = scale > 0 ? scale : windowScale(screen);

    setWindowTitle("Revotek Office");
    setWindowIcon(QIcon(":/app.ico"));
    setAttribute(Qt::WA_StyledBackground);
    setAttribute(Qt::WA_QuitOnClose, false);
    setFixedSize(px(WIDTH), px(HEIGHT));
    move(screen->availableGeometry().center() - QPoint(px(WIDTH) / 2, px(HEIGHT) / 2 + 15));
    if (owner)
        SetWindowLongPtrW(reinterpret_cast<HWND>(winId()), GWLP_HWNDPARENT, reinterpret_cast<LONG_PTR>(owner));
    QVBoxLayout *outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    build();
    go(firstScreen());
}

void CActivationDialog::changeLanguage(const QString &locale)
{
    if (m_busy)
        return;
    // Dựng lại mọi màn hình bằng ngôn ngữ mới, giữ màn hình đang mở và những gì khách đã điền.
    const Screen screen = Screen(m_pages->currentIndex());
    QMap<QString, QString> typed;
    for (auto it = m_fields.cbegin(); it != m_fields.cend(); ++it)
        typed[it.key()] = it.value()->text();
    const QString key = m_key->text();
    const bool consent = m_consent->isChecked(), marketing = m_marketing->isChecked();

    LicenseText::setLanguage(locale);
    setUpdatesEnabled(false);
    delete m_body;
    m_fields.clear();
    m_errors.clear();
    build();
    for (auto it = typed.cbegin(); it != typed.cend(); ++it)
        m_fields[it.key()]->setText(it.value());
    m_key->setText(key);
    m_consent->setChecked(consent);
    m_marketing->setChecked(marketing);
    go(screen);
    setUpdatesEnabled(true);
    if (languageChanged)
        languageChanged(LicenseText::LANGS[LicenseText::language()].code);
}

void CActivationDialog::build()
{
    setStyleSheet(scaled(QString(STYLE).replace("@FONT", LicenseText::LANGS[LicenseText::language()].font), m_scale));
    m_body = new QWidget;
    layout()->addWidget(m_body);
    QVBoxLayout *root = new QVBoxLayout(m_body);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    QFrame *top = new QFrame;
    top->setObjectName("top");
    top->setFixedHeight(px(72));
    QHBoxLayout *topRow = new QHBoxLayout(top);
    topRow->setContentsMargins(px(48), 0, px(40), 0);
    QLabel *logo = new QLabel;
    logo->setAccessibleName("Revotek");
    logo->setPixmap(QPixmap(":/license/logo.png").scaledToHeight(px(50), Qt::SmoothTransformation));
    topRow->addWidget(logo);
    topRow->addStretch();
    QVBoxLayout *topRight = new QVBoxLayout;
    topRight->setSpacing(px(2));
    QHBoxLayout *langs = new QHBoxLayout;
    langs->setSpacing(px(2));
    langs->addStretch();
    for (int i = 0; i < LicenseText::LANG_COUNT; ++i) {
        const LicenseText::Lang &lang = LicenseText::LANGS[i];
        const QString code = lang.code;
        const bool active = i == LicenseText::language();
        // Nút này bị xóa khi dựng lại màn hình, nên đổi ngôn ngữ sau khi xử lý xong cú bấm.
        QPushButton *b = button(lang.name, active ? "langOn" : "lang", [this, code, active] {
            if (!active)
                QTimer::singleShot(0, this, [this, code] { changeLanguage(code); });
        });
        b->setFocusPolicy(Qt::TabFocus);
        langs->addWidget(b);
    }
    QLabel *support = new QLabel(L("Hỗ trợ: %1").arg(SUPPORT));
    support->setProperty("kind", "support");
    support->setAlignment(Qt::AlignRight);
    support->setContentsMargins(0, 0, px(8), 0);
    topRight->addStretch();
    topRight->addLayout(langs);
    topRight->addWidget(support);
    topRight->addStretch();
    topRow->addLayout(topRight);
    root->addWidget(top);

    m_pages = new QStackedWidget;
    root->addWidget(m_pages);
    for (int i = 0; i < ScreenCount; ++i)
        m_pages->addWidget(new QWidget);

    // 1. Lần mở đầu tiên
    QVBoxLayout *page = addPage(Welcome, L("Bắt đầu dùng Revotek Office"), L("Dùng thử không cần điền thông tin. Bạn có thể đăng ký nhận key miễn phí bất cứ lúc nào."));
    QVBoxLayout *choices = new QVBoxLayout;
    choices->setSpacing(px(12));
    choices->addWidget(choice(L("Đăng ký ngay"), L("Điền thông tin, nhận key qua email. Cần kết nối mạng."), true, [this] { go(Register); }));
    choices->addWidget(choice(L("Dùng thử 30 ngày"), L("Đủ chức năng, không cần key."), false, [this] { startTrial(); }));
    choices->addWidget(choice(L("Tôi đã có key"), L("Nhập key trong email Revotek đã gửi."), false, [this] { go(Key); }));
    page->addLayout(choices);
    page->addStretch();

    // 2. Đăng ký
    page = addPage(Register, L("Đăng ký nhận key"), L("Revotek gửi key tới email bạn điền dưới đây."));
    QGridLayout *grid = new QGridLayout;
    grid->setHorizontalSpacing(px(20));
    grid->setVerticalSpacing(px(4));
    const struct { const char *id, *label; int max; } fields[] = {
        { "name", "Tên người dùng", 120 }, { "company", "Tên công ty", 200 }, { "email", "Email", 254 }, { "phone", "Số điện thoại", 20 } };
    for (int i = 0; i < 4; ++i) {
        const QString id = fields[i].id;
        QLabel *name = label(L(fields[i].label), "label"), *err = label("", "error");
        QLineEdit *edit = new QLineEdit;
        edit->setMaxLength(fields[i].max);
        edit->setAccessibleName(L(fields[i].label));
        name->setBuddy(edit);
        err->setFixedHeight(px(26));
        err->setAlignment(Qt::AlignLeft | Qt::AlignTop);
        grid->addWidget(name, i / 2 * 3, i % 2);
        grid->addWidget(edit, i / 2 * 3 + 1, i % 2);
        grid->addWidget(err, i / 2 * 3 + 2, i % 2);
        m_fields[id] = edit;
        m_errors[id] = err;
        connect(edit, &QLineEdit::textEdited, err, [err] { err->clear(); });
        connect(edit, &QLineEdit::returnPressed, this, [this] { submitForm(); });
    }
    page->addLayout(grid);
    QVBoxLayout *checks = new QVBoxLayout;
    checks->setSpacing(px(8));
    m_consent = new QCheckBox(L("Tôi đồng ý để Revotek xử lý thông tin này để cấp key và hỗ trợ sử dụng."));
    m_marketing = new QCheckBox(L("Gửi cho tôi tin khuyến mãi của Revotek (không bắt buộc)."));
    m_errors["consent"] = label("", "error");
    connect(m_consent, &QCheckBox::toggled, this, [this] { m_errors["consent"]->clear(); });
    checks->addWidget(m_consent);
    checks->addWidget(m_errors["consent"]);
    checks->addWidget(m_marketing);
    page->addLayout(checks);
    page->addWidget(m_formError = label("", "alert"));
    page->addStretch();
    m_submit = button(L("Gửi key cho tôi"), "primary", [this] { submitForm(); });
    addRow(page, { m_submit, button(L("Quay lại"), "link", [this] { go(firstScreen()); }) });

    // 3. Đã gửi email
    page = addPage(Sent, L("Đã gửi key tới email"), "", nullptr, &m_sentText);
    QFrame *again = new QFrame;
    again->setObjectName("again");
    QHBoxLayout *againRow = new QHBoxLayout(again);
    againRow->setContentsMargins(0, px(8), 0, px(8));
    QLabel *question = new QLabel(L("Chưa nhận được?"));
    question->setProperty("kind", "text");
    againRow->addWidget(question);
    againRow->addSpacing(px(8));
    againRow->addWidget(m_resend = button(L("Gửi lại"), "link", [this] { submitForm(); }));
    againRow->addWidget(button(L("Sửa địa chỉ email"), "link", [this] { go(Register); m_fields["email"]->setFocus(); m_fields["email"]->selectAll(); }));
    againRow->addStretch();
    page->addWidget(again);
    page->addWidget(m_sentError = label("", "alert"));
    page->addStretch();
    m_later = button("", "link", [this] { firstScreen() == Welcome ? startTrial() : go(firstScreen()); });
    addRow(page, { button(L("Nhập key"), "primary", [this] { go(Key); }), m_later });

    // 4, 5. Nhập key
    page = addPage(Key, L("Nhập key kích hoạt"), L("Dán key trong email Revotek đã gửi. Cần kết nối mạng một lần để kích hoạt, sau đó dùng được khi không có mạng."));
    QVBoxLayout *keyBox = new QVBoxLayout;
    keyBox->setSpacing(px(6));
    keyBox->addWidget(label(L("Key"), "label"));
    m_key = new QLineEdit;
    m_key->setObjectName("key");
    m_key->setAccessibleName(L("Key"));
    m_key->setPlaceholderText("XXXXX-XXXXX-XXXXX-XXXXX-XXXXX");
    connect(m_key, &QLineEdit::textEdited, this, [this](const QString &text) {
        const int typed = CLicense::formatKey(text.left(m_key->cursorPosition())).size();
        const QString code = CLicense::formatKey(text);
        // Con trỏ đứng cuối một nhóm 5 ký tự thì nhảy qua dấu gạch.
        const int pos = typed < code.size() && code.at(typed) == '-' && text.size() > typed ? typed + 1 : typed;
        m_key->setText(code);
        m_key->setCursorPosition(pos);
        m_keyError->hide();
    });
    connect(m_key, &QLineEdit::returnPressed, this, [this] { activateKey(); });
    keyBox->addWidget(m_key);
    page->addLayout(keyBox);
    page->addWidget(m_keyError = label("", "alert"));
    page->addWidget(button(L("Máy không có mạng? Kích hoạt bằng file"), "linkLeft", [this] { go(Offline); }), 0, Qt::AlignLeft);
    page->addStretch();
    m_activate = button(L("Kích hoạt"), "primary", [this] { activateKey(); });
    addRow(page, { m_activate, button(L("Quay lại"), "link", [this] { go(firstScreen()); }) }, button(L("Chưa có key? Đăng ký"), "link", [this] { go(Register); }));

    // Kích hoạt không cần mạng
    page = addPage(Offline, L("Kích hoạt khi không có mạng"), L("Gửi key và mã máy dưới đây cho Revotek (%1) để nhận file kích hoạt. File chỉ dùng được trên máy này.").arg(SUPPORT));
    QVBoxLayout *codeBox = new QVBoxLayout;
    codeBox->setSpacing(px(6));
    codeBox->addWidget(label(L("Mã máy"), "label"));
    const QString id = m_license.machineId();
    QLabel *code = label(id.isEmpty() ? L("Không đọc được mã máy") : id.left(32) + "\n" + id.mid(32), "code");
    code->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    codeBox->addWidget(code);
    QPushButton *copy = button(L("Sao chép mã máy"), "linkLeft", [] {});
    connect(copy, &QPushButton::clicked, this, [copy, id] { QApplication::clipboard()->setText(id); copy->setText(L("Đã sao chép")); });
    copy->setEnabled(!id.isEmpty());
    codeBox->addWidget(copy, 0, Qt::AlignLeft);
    page->addLayout(codeBox);
    page->addWidget(m_offlineError = label("", "alert"));
    page->addStretch();
    addRow(page, { button(L("Chọn file kích hoạt"), "primary", [this] { importFile(); }), button(L("Quay lại"), "link", [this] { go(Key); }) });

    // 6. Đã kích hoạt
    page = addPage(Done, L("Đã kích hoạt"), L("Máy này dùng được Revotek Office từ bây giờ, kể cả khi không có mạng. Bạn không cần nhập lại key."));
    page->addStretch();
    addRow(page, { button(m_owner ? L("Đóng") : L("Mở Revotek Office"), "primary", [this] { accept(); }) });

    // Bắt đầu dùng thử; 7, 8. Nhắc và hết hạn
    auto addBar = [this](QVBoxLayout *to) {
        QVBoxLayout *box = new QVBoxLayout;
        box->setSpacing(px(8));
        QWidget *bar = new DayBar(m_scale);
        box->addWidget(bar);
        QHBoxLayout *ends = new QHBoxLayout;
        QLabel *first = label(L("Ngày 1"), "small"), *last = label(L("Ngày 30"), "small");
        last->setAlignment(Qt::AlignRight);
        ends->addWidget(first);
        ends->addWidget(last);
        box->addLayout(ends);
        to->addLayout(box);
        return bar;
    };
    page = addPage(TrialStarted, L("Đã bắt đầu dùng thử"), L("Bạn dùng đủ chức năng trong 30 ngày. Muốn đăng ký, mở menu và chọn “Đăng ký”."));
    addBar(page);
    page->addStretch();
    addRow(page, { button(L("Mở Revotek Office"), "primary", [this] { accept(); }) });

    page = addPage(Home, "", "", &m_homeTitle, &m_homeText);
    m_homeBar = addBar(page);
    page->addStretch();
    const bool usable = m_license.status().usable();
    addRow(page, { button(usable ? L("Đăng ký") : L("Đăng ký nhận key"), "primary", [this] { go(Register); }), button(L("Nhập key"), "plain", [this] { go(Key); }),
                   button(usable ? L("Để sau") : L("Thoát"), "link", [this] { reject(); }) });
}

CActivationDialog::Screen CActivationDialog::firstScreen()
{
    return m_license.status().state == CLicense::State::NotStarted ? Welcome : Home;
}

void CActivationDialog::go(Screen screen)
{
    m_formError->hide();
    m_sentError->hide();
    m_keyError->hide();
    m_offlineError->hide();
    if (screen == Sent) {
        m_sentText->setText(L("Kiểm tra hộp thư <b style=\"color:#17212b\">%1</b>. Nếu chưa thấy sau vài phút, xem thêm mục thư rác.")
                                .arg(m_fields["email"]->text().trimmed().toHtmlEscaped()));
        m_later->setText(firstScreen() == Welcome ? L("Dùng thử trong lúc chờ") : L("Quay lại"));
    } else if (screen == Home) {
        const CLicense::Status st = m_license.status();
        if (st.state == CLicense::State::KeyExpired) {
            m_homeTitle->setText(L("Key đã hết hạn"));
            m_homeText->setText(L("Liên hệ Revotek (%1) để gia hạn, rồi nhập lại key. File của bạn vẫn còn nguyên trên máy.").arg(SUPPORT));
        } else if (st.state == CLicense::State::Trial) {
            m_homeTitle->setText(L("Còn %1 ngày dùng thử").arg(st.daysLeft));
            m_homeText->setText(L("Đăng ký miễn phí để nhận key và dùng tiếp sau khi hết thời gian này."));
        } else {
            m_homeTitle->setText(L("Đã hết 30 ngày dùng thử"));
            m_homeText->setText(L("Nhập key để tiếp tục dùng Revotek Office. File của bạn vẫn còn nguyên trên máy."));
        }
        static_cast<DayBar*>(m_homeBar)->setUsed(qMin(st.daysUsed, REVOTEK_TRIAL_DAYS));
        m_homeBar->setVisible(st.state != CLicense::State::KeyExpired);
    }
    m_pages->setCurrentIndex(screen);
    if (screen == Register)
        m_fields["name"]->setFocus();
    else if (screen == Key)
        m_key->setFocus();
    else
        for (QPushButton *b : m_pages->currentWidget()->findChildren<QPushButton*>())
            if (b->property("kind") == "primary" || b->property("kind") == "choiceMain")
                b->setFocus();
}

QVBoxLayout *CActivationDialog::addPage(Screen screen, const QString &title, const QString &text, QLabel **titleOut, QLabel **textOut)
{
    QVBoxLayout *page = new QVBoxLayout(m_pages->widget(screen));
    page->setContentsMargins(px(48), px(32), px(48), px(36));
    page->setSpacing(px(20));
    QVBoxLayout *head = new QVBoxLayout;
    head->setSpacing(px(8));
    QLabel *t = label(title, "title"), *b = label(text, "text");
    head->addWidget(t);
    head->addWidget(b);
    page->addLayout(head);
    if (titleOut) *titleOut = t;
    if (textOut) *textOut = b;
    return page;
}

QPushButton *CActivationDialog::button(const QString &text, const char *kind, std::function<void()> action)
{
    QPushButton *b = new QPushButton(text);
    b->setProperty("kind", kind);
    b->setAutoDefault(false);
    b->setCursor(Qt::PointingHandCursor);
    connect(b, &QPushButton::clicked, this, [this, action] { if (!m_busy) action(); });
    return b;
}

QPushButton *CActivationDialog::choice(const QString &text, const QString &note, bool primary, std::function<void()> action)
{
    QPushButton *b = button(QString(), primary ? "choiceMain" : "choice", action);
    b->setAccessibleName(text + ". " + note);
    QVBoxLayout *box = new QVBoxLayout(b);
    box->setContentsMargins(px(22), px(16), px(22), px(16));
    box->setSpacing(px(4));
    for (QLabel *l : { label(text, primary ? "choiceTitleMain" : "choiceTitle"), label(note, primary ? "choiceNoteMain" : "choiceNote") }) {
        l->setAttribute(Qt::WA_TransparentForMouseEvents);
        box->addWidget(l);
    }
    return b;
}

void CActivationDialog::addRow(QVBoxLayout *page, std::initializer_list<QWidget*> left, QWidget *right)
{
    QHBoxLayout *row = new QHBoxLayout;
    row->setSpacing(px(12));
    for (QWidget *w : left)
        row->addWidget(w);
    row->addStretch();
    if (right)
        row->addWidget(right);
    page->addLayout(row);
}

void CActivationDialog::post(const QString &path, const QJsonObject &data, std::function<void(const LicenseClient::Reply&)> then)
{
    // Gọi mạng ở luồng phụ để cửa sổ không bị treo. Đóng cửa sổ giữa chừng thì bỏ kết quả.
    auto reply = std::make_shared<LicenseClient::Reply>();
    const QString server = m_server;
    QThread *worker = QThread::create([reply, server, path, data] { *reply = LicenseClient::post(server, path, data); });
    const QString labels[] = { m_submit->text(), m_resend->text(), m_activate->text() };
    m_busy = true;
    m_submit->setText(L("Đang gửi…"));
    m_resend->setText(L("Đang gửi…"));
    m_activate->setText(L("Đang kích hoạt…"));
    for (QPushButton *b : { m_submit, m_resend, m_activate })
        b->setEnabled(false);
    connect(worker, &QThread::finished, worker, &QObject::deleteLater);
    connect(worker, &QThread::finished, this, [=] {
        m_busy = false;
        m_submit->setText(labels[0]);
        m_resend->setText(labels[1]);
        m_activate->setText(labels[2]);
        for (QPushButton *b : { m_submit, m_resend, m_activate })
            b->setEnabled(true);
        then(*reply);
    });
    worker->start();
}

QString CActivationDialog::networkError(LicenseClient::Reply::Error error)
{
    return error == LicenseClient::Reply::NoNetwork ? L("Máy này chưa có kết nối mạng") : L("Máy chủ Revotek chưa phản hồi");
}

static QString alertText(const QString &text, const QString &help)
{
    return "<p style=\"margin:0;color:#a8261c;font-weight:600\">" + text.toHtmlEscaped() + "</p><p style=\"margin:4px 0 0 0\">" + help.toHtmlEscaped() + "</p>";
}

void CActivationDialog::submitForm()
{
    if (m_busy)
        return;
    const bool resend = m_pages->currentIndex() == Sent;
    QLabel *alert = resend ? m_sentError : m_formError;
    alert->hide();

    QJsonObject form;
    for (auto it = m_fields.cbegin(); it != m_fields.cend(); ++it)
        form[it.key()] = it.value()->text().trimmed();
    QMap<QString, QString> wrong;
    if (form["name"].toString().isEmpty())
        wrong["name"] = L("Điền tên người dùng.");
    if (form["company"].toString().isEmpty())
        wrong["company"] = L("Điền tên công ty.");
    if (!QRegularExpression("^[^@\\s]+@[^@\\s]+\\.[^@\\s]+$").match(form["email"].toString()).hasMatch())
        wrong["email"] = L("Email chưa đúng, ví dụ ten@congty.vn.");
    if (!QRegularExpression("^(\\+84|0)\\d{9,10}$").match(form["phone"].toString().remove(QRegularExpression("[\\s.\\-]"))).hasMatch())
        wrong["phone"] = L("Số điện thoại chưa đúng.");
    if (!m_consent->isChecked())
        wrong["consent"] = L("Cần đồng ý xử lý thông tin để nhận key.");

    auto showWrong = [this](const QMap<QString, QString> &list) {
        for (auto it = m_errors.cbegin(); it != m_errors.cend(); ++it)
            it.value()->setText(list.value(it.key()));
        for (const char *id : { "name", "company", "email", "phone" })
            if (list.contains(id)) {
                m_fields[id]->setFocus();
                break;
            }
    };
    showWrong(wrong);
    if (!wrong.isEmpty())
        return;

    form["consent"] = true;
    form["marketing"] = m_marketing->isChecked();
    post("/api/v1/register", form, [=](const LicenseClient::Reply &r) {
        const QString code = r.body["code"].toString();
        if (r.error == LicenseClient::Reply::None && code == "sent") {
            go(Sent);
            m_resend->setText(resend ? L("Đã gửi lại") : L("Gửi lại"));
            return;
        }
        const QJsonObject fields = r.body["fields"].toObject();
        if (r.error == LicenseClient::Reply::None && !fields.isEmpty()) {
            QMap<QString, QString> list;
            for (auto it = fields.begin(); it != fields.end(); ++it)
                list[it.key()] = fieldText(it.key(), it.value().toString());
            go(Register);
            showWrong(list);
            return;
        }
        alert->setText(r.error != LicenseClient::Reply::None
                ? alertText(networkError(r.error), r.error == LicenseClient::Reply::NoNetwork ? L("Kết nối mạng rồi bấm gửi lại.") : L("Thử lại sau ít phút, hoặc gọi Revotek: %1.").arg(SUPPORT))
                : alertText(serverText(r.body), L("Cần hỗ trợ, gọi Revotek: %1.").arg(SUPPORT)));
        alert->show();
    });
}

void CActivationDialog::showKeyError(const QString &text, const QString &help)
{
    m_keyError->setText(alertText(text, help));
    m_keyError->show();
    m_key->setFocus();
}

void CActivationDialog::activateKey()
{
    if (m_busy)
        return;
    m_keyError->hide();
    const QString hint = L("Key có 25 ký tự. Bạn nên sao chép từ email rồi dán vào đây.");
    if (QString(m_key->text()).remove('-').size() < 25)
        return showKeyError(L("Key chưa đủ ký tự"), hint);
    const QString key = CLicense::normalizeKey(m_key->text());
    if (key.isEmpty())
        return showKeyError(L("Key không đúng"), hint);
    if (m_license.machineId().isEmpty())
        return showKeyError(L("Không đọc được mã máy"), L("Gọi Revotek để được hỗ trợ: %1.").arg(SUPPORT));

    wchar_t name[MAX_COMPUTERNAME_LENGTH + 1] = L"";
    DWORD size = MAX_COMPUTERNAME_LENGTH + 1;
    GetComputerNameW(name, &size);
    const QJsonObject data{ { "key", key }, { "machine_id", m_license.machineId() }, { "machine_name", QString::fromWCharArray(name) } };
    post("/api/v1/activate", data, [=](const LicenseClient::Reply &r) {
        if (r.error != LicenseClient::Reply::None)
            return showKeyError(networkError(r.error), r.error == LicenseClient::Reply::NoNetwork ? L("Kết nối mạng rồi bấm Kích hoạt lần nữa.") : L("Thử lại sau ít phút, hoặc gọi Revotek: %1.").arg(SUPPORT));
        const QString code = r.body["code"].toString();
        if (code == "activated") {
            const QString why = m_license.install(r.body["certificate"].toString());
            if (why.isEmpty())
                return go(Done);
            return showKeyError(L(why), L("Kiểm tra ngày giờ trên máy, hoặc gọi Revotek: %1.").arg(SUPPORT));
        }
        showKeyError(serverText(r.body),
                     code == "seats_full" ? L("Liên hệ Revotek để tăng số máy hoặc gỡ một máy cũ: %1.").arg(SUPPORT)
                     : code == "key_invalid" ? hint
                     : L("Cần hỗ trợ, gọi Revotek: %1.").arg(SUPPORT));
    });
}

void CActivationDialog::importFile()
{
    m_offlineError->hide();
    const QString path = QFileDialog::getOpenFileName(this, L("Chọn file kích hoạt"), QString(), L("File kích hoạt") + " (*.lic);;" + L("Tất cả") + " (*.*)");
    if (path.isEmpty())
        return;
    QFile f(path);
    const QString why = f.open(QIODevice::ReadOnly) ? m_license.install(QString::fromUtf8(f.read(8192))) : L("Không mở được file này");
    if (why.isEmpty())
        return go(Done);
    m_offlineError->setText(alertText(L(why), L("Kiểm tra lại file Revotek đã gửi, hoặc gọi %1.").arg(SUPPORT)));
    m_offlineError->show();
}

void CActivationDialog::startTrial()
{
    m_license.startTrial();
    go(TrialStarted);
}
