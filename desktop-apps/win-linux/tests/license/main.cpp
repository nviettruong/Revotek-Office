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
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QSettings>
#include <QStackedWidget>
#include <QStyleFactory>
#include <QTemporaryDir>
#include <QtTest>
#include <cstdio>

static int g_failed = 0, g_passed = 0;
#define CHECK(cond) do { if (cond) ++g_passed; else { ++g_failed; fprintf(stderr, "SAI dong %d: %s\n", __LINE__, #cond); } } while (0)

typedef CLicense::State S;
// Mỗi tiến trình một nhánh registry, để chạy song song các phần.
static const QString REG_ROOT = QString("HKEY_CURRENT_USER\\Software\\RevotekOfficeTest%1").arg(GetCurrentProcessId());
static const QString ME(64, 'a');
static QDate g_today(2026, 12, 28);

struct Sandbox {
    QTemporaryDir dir;
    CLicense license;
    Sandbox(const QString &machine = ME) : license({ dir.path() + "/license", REG_ROOT + "\\License", REVOTEK_KEY_PUBLIC, machine, [] { return g_today; } })
    {
        g_today = QDate(2026, 12, 28);
        clearReg();
    }
    ~Sandbox() { clearReg(); }
    static void clearReg() { QSettings r(REG_ROOT, QSettings::NativeFormat); r.clear(); r.sync(); }
    CLicense::Status on(int day) { g_today = QDate(2026, 12, 28).addDays(day - 1); return license.status(); }
};

static void testLogic(const QJsonObject &v)
{
    auto cert = [&v](const char *name) { return v[name].toString(); };
    {   // dùng thử
        Sandbox s;
        CHECK(s.license.status().state == S::NotStarted && !s.license.status().usable());
        CHECK(s.license.startTrial());
        CHECK(s.on(1).daysLeft == 30 && s.on(1).usable());
        CHECK(s.on(20).daysUsed + 1 < REVOTEK_REMIND_FROM_DAY);
        CHECK(s.on(21).daysUsed + 1 == REVOTEK_REMIND_FROM_DAY && s.on(21).daysLeft == 10);
        CHECK(s.on(30).daysLeft == 1 && s.on(30).usable());
        CHECK(s.on(31).state == S::TrialOver && !s.on(31).usable());
        CHECK(s.on(2).state == S::TrialOver);               // chỉnh lùi đồng hồ
        CHECK(s.license.startTrial() && s.on(31).state == S::TrialOver);    // bấm dùng thử lại
        QFile::remove(s.dir.path() + "/license/dung-thu.dat");
        CHECK(s.on(31).state == S::TrialOver);              // xóa file, còn registry
    }
    {   // xóa registry, còn file
        Sandbox s;
        s.license.startTrial();
        s.on(31);
        Sandbox::clearReg();
        CHECK(s.on(31).state == S::TrialOver);
    }
    {   // giấy kích hoạt
        Sandbox s;
        CHECK(!s.license.install("").isEmpty());
        CHECK(!s.license.install("abc.def").isEmpty());
        CHECK(!s.license.install(cert("tampered")).isEmpty());
        CHECK(!s.license.install(cert("forged")).isEmpty());
        CHECK(!s.license.install(cert("product")).isEmpty());
        CHECK(s.license.install(cert("other")).contains("máy khác"));
        CHECK(s.license.install(cert("expired")).contains("hết hạn"));
        CHECK(s.license.status().state == S::NotStarted);
        CHECK(s.license.install(cert("ok") + "\r\n").isEmpty());
        CHECK(s.license.status().state == S::Activated);
        CHECK(s.on(4000).state == S::Activated);
    }
    {   // key có hạn, hết đúng ngày
        Sandbox s;
        CHECK(s.license.install(cert("until")).isEmpty());  // hạn 31/12/2026
        CHECK(s.on(4).state == S::Activated);
        CHECK(s.on(5).state == S::KeyExpired && !s.on(5).usable());
    }
    {   // kích hoạt sau khi hết dùng thử; đồng hồ từng bị chỉnh tới tương lai
        Sandbox s;
        s.license.startTrial();
        CHECK(s.on(3000).state == S::TrialOver);
        g_today = QDate(2026, 12, 29);
        CHECK(s.license.install(cert("until")).isEmpty() && s.license.status().state == S::Activated);
    }
    {   // file giấy kích hoạt chép từ máy khác
        Sandbox a, b(QString(64, 'b'));
        CHECK(a.license.install(cert("ok")).isEmpty());
        QDir().mkpath(b.dir.path() + "/license");
        CHECK(QFile::copy(a.dir.path() + "/license/kich-hoat.lic", b.dir.path() + "/license/kich-hoat.lic"));
        CHECK(!b.license.status().usable());
    }
    const QString key = cert("key");
    CHECK(CLicense::normalizeKey(" " + CLicense::formatKey(key).toLower() + " ") == key);
    QString typo = key;
    typo[3] = typo[3] == 'A' ? 'B' : 'A';
    CHECK(CLicense::normalizeKey(typo).isEmpty() || cert("typoValid") == "1");
    CHECK(CLicense::normalizeKey(key.left(24)).isEmpty() && CLicense::normalizeKey("").isEmpty());
    CHECK(CLicense::formatKey("abcde-fgh") == "ABCDE-FGH");

    const QString id = LicenseClient::machineId();
    CHECK(id.size() == 64 && id == LicenseClient::machineId());
}

/* Bấm thật vào các màn hình, gọi máy chủ thử, chụp từng màn hình. */
struct Driver {
    CActivationDialog d;
    QString out;
    double scale;
    static int shot;
    Driver(CLicense &l, const QString &server, const QString &dir, double scale = 0) : d(l, server, nullptr, scale), out(dir), scale(scale > 0 ? scale : d.width() / 760.0) { d.show(); QTest::qWait(50); }
    QWidget *page() { return d.findChild<QStackedWidget*>()->currentWidget(); }
    bool click(const QString &text)
    {
        for (QPushButton *b : page()->findChildren<QPushButton*>())
            if ((b->text().startsWith(text) || b->accessibleName().startsWith(text)) && b->isVisible()) {
                QTest::mouseClick(b, Qt::LeftButton);
                return true;
            }
        fprintf(stderr, "khong thay nut: %s\n", text.toUtf8().constData());
        return false;
    }
    QLineEdit *field(const QString &name)
    {
        for (QLineEdit *e : page()->findChildren<QLineEdit*>())
            if (e->accessibleName() == name) return e;
        return nullptr;
    }
    void type(const QString &name, const QString &text) { field(name)->clear(); field(name)->setFocus(); QTest::keyClicks(field(name), text); }
    bool shows(const QString &text)
    {
        for (QLabel *l : page()->findChildren<QLabel*>())
            if (l->isVisible() && l->text().contains(text)) return true;
        return false;
    }
    bool waitFor(const QString &text, int ms = 25000) { return QTest::qWaitFor([&] { return shows(text); }, ms); }
    void snap(const QString &name)
    {
        QTest::qWait(60);
        d.grab().save(QString("%1/%2-%3.png").arg(out).arg(++shot, 2, 10, QChar('0')).arg(name));
        for (QPushButton *b : page()->findChildren<QPushButton*>())     // nút đủ cao và nằm gọn trong khung
            if (b->isVisible() && (b->height() < 43 * scale || !b->parentWidget()->rect().contains(b->geometry()))) {
                ++g_failed;
                fprintf(stderr, "nut sai cho o %s: %s cao %d\n", name.toUtf8().constData(), b->text().toUtf8().constData(), b->height());
            }
        for (QLabel *l : page()->findChildren<QLabel*>())       // chữ có bị cắt không
            if (l->isVisible() && !l->text().isEmpty()) {
                const int need = l->wordWrap() ? l->heightForWidth(l->width()) : l->sizeHint().height();
                if (l->height() < need || (!l->wordWrap() && l->width() < l->sizeHint().width())) {
                    ++g_failed;
                    fprintf(stderr, "chu bi cat o %s: %s\n", name.toUtf8().constData(), l->text().toUtf8().constData());
                }
            }
    }
};
int Driver::shot = 0;

static void testFlow(const QJsonObject &v, const QString &server, const QString &out)
{
    const QString key1 = v["key1"].toString(), key2 = v["key2"].toString();
    {
        Sandbox s;
        Driver w(s.license, server, out);
        CHECK(w.shows("Bắt đầu dùng"));
        w.snap("lan-dau");
        CHECK(w.click("Đăng ký ngay"));
        CHECK(w.click("Gửi key cho tôi"));
        CHECK(w.shows("Điền tên người dùng.") && w.shows("Số điện thoại chưa đúng.") && w.shows("Cần đồng ý"));
        w.snap("dang-ky-thieu");
        w.type("Tên người dùng", "Nguyen Van Thu");
        w.type("Tên công ty", "Cong ty Thu Nghiem");
        w.type("Email", "nguoi.dung@congty-thu.vn");
        w.type("Số điện thoại", "0906 199 055");
        w.d.findChildren<QCheckBox*>().first()->click();
        w.snap("dang-ky-du");
        CHECK(w.click("Gửi key cho tôi"));
        CHECK(w.waitFor("Đã gửi key tới email") && w.shows("nguoi.dung@congty-thu.vn"));
        w.snap("da-gui");
        CHECK(w.click("Gửi lại"));
        CHECK(QTest::qWaitFor([&] { for (auto *b : w.page()->findChildren<QPushButton*>()) if (b->text() == "Đã gửi lại") return true; return false; }, 25000));
        CHECK(w.click("Dùng thử trong lúc chờ"));
        CHECK(w.shows("Đã bắt đầu dùng thử") && s.license.status().usable());
        w.snap("bat-dau-dung-thu");
        CHECK(w.click("Mở Revotek Office") && !w.d.isVisible());
    }
    {   // kích hoạt máy thứ nhất
        Sandbox s;
        Driver w(s.license, server, out);
        w.click("Tôi đã có key");
        w.type("Key", "abc");
        w.click("Kích hoạt");
        CHECK(w.shows("Key chưa đủ ký tự"));
        QString typo = key1;
        typo[0] = typo[0] == 'A' ? 'B' : 'A';
        w.type("Key", typo.toLower());
        CHECK(w.field("Key")->text() == CLicense::formatKey(typo));
        w.click("Kích hoạt");
        CHECK(w.shows("Key không đúng") || v["typoValid"].toString() == "1");
        w.type("Key", v["unknown"].toString());
        w.click("Kích hoạt");
        CHECK(w.waitFor("Key không đúng. Kiểm tra lại"));
        w.snap("key-sai");
        w.type("Key", key1);
        w.snap("nhap-key");
        w.click("Kích hoạt");
        CHECK(w.waitFor("Đã kích hoạt"));
        CHECK(s.license.status().state == S::Activated);
        w.snap("da-kich-hoat");
    }
    {   // máy thứ hai với key 1 máy, key khóa, key hết hạn
        Sandbox s(QString(64, 'c'));
        Driver w(s.license, server, out);
        w.click("Tôi đã có key");
        w.type("Key", key1);
        w.click("Kích hoạt");
        CHECK(w.waitFor("quá số lượng máy cho phép (1/1)"));
        CHECK(!s.license.status().usable());
        w.snap("qua-so-may");
        w.type("Key", v["locked"].toString());
        w.click("Kích hoạt");
        CHECK(w.waitFor("bị khóa"));
        w.type("Key", v["expiredKey"].toString());
        w.click("Kích hoạt");
        CHECK(w.waitFor("hết hạn"));
        CHECK(w.click("Máy không có mạng"));
        w.snap("khong-co-mang");
    }
    {   // nhắc từ ngày 21
        Sandbox s;
        s.license.startTrial();
        s.on(21);
        Driver w(s.license, server, out);
        CHECK(w.shows("Còn 10 ngày dùng thử"));
        w.snap("nhac-ngay-21");
        CHECK(w.click("Để sau") && s.license.status().usable());
    }
    {   // hết dùng thử; máy chủ tắt; không có mạng; rồi kích hoạt được
        Sandbox s(QString(64, 'd'));
        s.license.startTrial();
        s.on(31);
        {
            Driver w(s.license, "http://127.0.0.1:9", out);
            CHECK(w.shows("Đã hết 30 ngày dùng thử"));
            w.snap("het-dung-thu");
            w.click("Nhập key");
            w.type("Key", key2);
            w.click("Kích hoạt");
            CHECK(w.waitFor("Máy chủ Revotek chưa phản hồi"));
            w.snap("may-chu-tat");
        }
        {
            Driver w(s.license, "https://khong-co-that.invalid", out);
            w.click("Nhập key");
            w.type("Key", key2);
            w.click("Kích hoạt");
            CHECK(w.waitFor("chưa có kết nối mạng"));
        }
        {   // không gửi dữ liệu qua http ra ngoài máy này
            auto r = LicenseClient::post("http://example.com", "/x", {});
            CHECK(r.error == LicenseClient::Reply::ServerDown && r.status == 0);
        }
        {
            Driver w(s.license, server, out);
            CHECK(w.click("Thoát") && !s.license.status().usable());
        }
        {   // đóng cửa sổ trong lúc đang gọi máy chủ
            Driver w(s.license, server, out);
            w.click("Nhập key");
            w.type("Key", key2);
            w.click("Kích hoạt");
            w.d.close();
        }
        QTest::qWait(1500);
        Driver w(s.license, server, out);
        w.click("Nhập key");
        w.type("Key", key2);
        w.click("Kích hoạt");
        CHECK(w.waitFor("Đã kích hoạt") && s.license.status().state == S::Activated);
    }
}

// Mọi màn hình ở các cỡ hiển thị của Windows: chữ không được bị cắt.
static void testScales(const QString &out)
{
    QFile qss(":/app/styles.qss");      // mở từ menu thì kiểu chung của ứng dụng cũng tác động
    qss.open(QIODevice::ReadOnly);
    CHECK(qss.size() > 0);
    qApp->setStyleSheet(QString::fromUtf8(qss.readAll()).arg("#eee", "#333", "#ddd", "#ccc", "#aaa", "#fff", "#eee"));
    for (double scale : { 0.9, 1.25, 1.5, 2.0 }) {
        Sandbox s;
        s.license.startTrial();
        s.on(25);
        Driver w(s.license, "http://127.0.0.1:9", out, scale);
        for (int i = 0; i < CActivationDialog::ScreenCount; ++i) {
            w.d.go(CActivationDialog::Screen(i));
            w.snap(QString("co-%1-man-%2").arg(int(scale * 100)).arg(i));
        }
    }
}

// Mọi màn hình bằng 5 ngôn ngữ, bấm nút góc phải phía trên để đổi.
static void testLanguages(const QJsonObject &v, const QString &server, const QString &out)
{
    typedef CActivationDialog D;
    Sandbox s(QString(64, 'c'));
    s.license.startTrial();
    s.on(25);
    Driver w(s.license, server, out);
    QStringList told;
    w.d.languageChanged = [&told](const QString &code) { told << code; };
    w.d.go(D::Register);
    w.type("Tên người dùng", "Nguyen Van Thu");
    w.d.findChildren<QCheckBox*>().first()->click();
    const char *const TITLES[] = { "Đăng ký nhận key", "Register for a key", "注册获取密钥", "註冊取得金鑰", "등록하고 키 받기", "登録してキーを受け取る" };
    const char *const SEATS[] = { "quá số lượng máy cho phép (1/1)", "maximum number of computers (1/1)", "已达上限（1/1）", "已達上限（1/1）", "초과했습니다(1/1)", "超えています（1/1）" };
    for (int step = 1; step <= LicenseText::LANG_COUNT; ++step) {
        const int i = step % LicenseText::LANG_COUNT;      // tiếng Việt sau cùng
        const LicenseText::Lang &lang = LicenseText::LANGS[i];
        for (QPushButton *b : w.d.findChildren<QPushButton*>())
            if (b->text() == QString::fromUtf8(lang.name)) { QTest::mouseClick(b, Qt::LeftButton); break; }
        QTest::qWait(60);
        CHECK(LicenseText::language() == i && !told.isEmpty() && told.last() == lang.code);
        CHECK(w.shows(QString::fromUtf8(TITLES[i])));       // vẫn ở màn hình đăng ký, còn nguyên phần đã điền
        CHECK(w.field(LicenseText::text("Tên người dùng"))->text() == "Nguyen Van Thu");
        CHECK(w.d.findChildren<QCheckBox*>().first()->isChecked());
        w.d.findChildren<QCheckBox*>().first()->setChecked(false);
        w.click(LicenseText::text("Gửi key cho tôi"));
        CHECK(w.shows(LicenseText::text("Điền tên công ty.")) && w.shows(LicenseText::text("Email chưa đúng, ví dụ ten@congty.vn.")));
        w.snap(QString("ngon-ngu-%1-thieu").arg(lang.code));
        w.d.findChildren<QCheckBox*>().first()->setChecked(true);
        for (int k = 0; k < D::ScreenCount; ++k) {
            w.d.go(D::Screen(k));
            w.snap(QString("ngon-ngu-%1-man-%2").arg(lang.code).arg(k));
            if (i)
                for (QWidget *x : w.d.findChildren<QWidget*>()) {
                    const QString t = x->property("text").toString();
                    if (x->isVisible() && t != "Tiếng Việt" && t.contains(QRegularExpression("[ăâđêôơưĂÂĐÊÔƠƯạảấầẩẫậắằẳẵặẹẻẽếềểễệỉịọỏốồổỗộớờởỡợụủứừửữự]"))) {
                        ++g_failed;
                        fprintf(stderr, "con tieng Viet o %s man %d: %s\n", lang.code, k, t.toUtf8().constData());
                    }
                }
        }
        w.d.go(D::Key);
        w.type(LicenseText::text("Key"), v["fullKey"].toString());
        w.click(LicenseText::text("Kích hoạt"));
        CHECK(w.waitFor(QString::fromUtf8(SEATS[i])));
        w.snap(QString("ngon-ngu-%1-qua-so-may").arg(lang.code));
        w.d.go(D::Register);
    }
    LicenseText::setLanguage("fr-FR");
    CHECK(LicenseText::language() == 1);
    LicenseText::setLanguage("vi");
    CHECK(LicenseText::language() == 0);
}

static QtMessageHandler g_oldHandler;
static void onMessage(QtMsgType type, const QMessageLogContext &context, const QString &text)
{
    if (text.startsWith("LicenseText")) ++g_failed;     // có câu chưa dịch
    g_oldHandler(type, context, text);
}

int main(int argc, char **argv)
{
    g_oldHandler = qInstallMessageHandler(onMessage);
    QCoreApplication::setAttribute(Qt::AA_DisableHighDpiScaling);
    QCoreApplication::setAttribute(Qt::AA_Use96Dpi);
    QApplication app(argc, argv);
    app.setStyle(QStyleFactory::create("Fusion"));
    if (argc < 2)
        return 2;
    QFile f(argv[1]);
    f.open(QIODevice::ReadOnly);
    const QJsonObject v = QJsonDocument::fromJson(f.readAll()).object();
    const QString part = argc > 4 ? argv[4] : "logic";
    if (part == "logic") testLogic(v);
    if (part == "flow") testFlow(v, argv[2], argv[3]);
    if (part == "languages") testLanguages(v, argv[2], argv[3]);
    if (part == "scales") testScales(argv[3]);
    fprintf(stderr, "%s: dat %d, sai %d\n", part.toUtf8().constData(), g_passed, g_failed);
    return g_failed ? 1 : 0;
}
