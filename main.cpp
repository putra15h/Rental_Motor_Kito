#include <QApplication>
#include <QMessageBox>
#include <QIcon>
#include "database.h"
#include "mainwindow.h"
#include "motorimage.h"
#include "logindialog.h"
#include <QCoreApplication>
#include <QEvent>
#include <QPushButton>
#include <QMessageBox>
#include <QPainter>
#include <QPainterPath>
#include <QLinearGradient>

// Merapikan & mempercantik semua kotak pesan:
// ikon bulat berwarna sesuai jenis pesan, latar bernuansa, tombol berwarna, tombol berbahasa Indonesia.
static QPixmap makeMsgIcon(QMessageBox::Icon ic, const QColor& c, bool success)
{
    const int S = 64;
    const qreal dpr = 2.0;
    QPixmap pm(int(S * dpr), int(S * dpr));
    pm.setDevicePixelRatio(dpr);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);
    QColor halo = c; halo.setAlpha(45);
    p.setBrush(halo);
    p.drawEllipse(QRectF(0, 0, S, S));
    QLinearGradient g(0, 0, S, S);
    g.setColorAt(0, c.lighter(125));
    g.setColorAt(1, c.darker(115));
    p.setBrush(g);
    p.drawEllipse(QRectF(9, 9, S - 18, S - 18));

    p.setPen(QPen(Qt::white, 4.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(Qt::NoBrush);
    if (success) {
        QPainterPath path;
        path.moveTo(21, 33); path.lineTo(29, 41); path.lineTo(44, 24);
        p.drawPath(path);
    } else if (ic == QMessageBox::Critical) {
        p.drawLine(24, 24, 40, 40);
        p.drawLine(40, 24, 24, 40);
    } else {
        QFont f; f.setBold(true); f.setPixelSize(30);
        p.setFont(f);
        const char *t = ic == QMessageBox::Question ? "?" : (ic == QMessageBox::Warning ? "!" : "i");
        p.drawText(QRectF(9, 9, S - 18, S - 18), Qt::AlignCenter, QString::fromLatin1(t));
    }
    return pm;
}

class MsgBoxPolish : public QObject
{
public:
    using QObject::QObject;
protected:
    bool eventFilter(QObject *o, QEvent *e) override
    {
        if (e->type() != QEvent::Show)
            return QObject::eventFilter(o, e);
        auto *mb = qobject_cast<QMessageBox*>(o);
        if (!mb || mb->property("kitoPolished").toBool())
            return QObject::eventFilter(o, e);
        mb->setProperty("kitoPolished", true);

        // Tombol berbahasa Indonesia
        struct M { QMessageBox::StandardButton b; const char *t; };
        const M map[] = { {QMessageBox::Yes, "Ya"}, {QMessageBox::No, "Tidak"},
                          {QMessageBox::Cancel, "Batal"}, {QMessageBox::Close, "Tutup"},
                          {QMessageBox::Ok, "OK"} };
        for (const auto &m : map)
            if (auto *btn = mb->button(m.b)) btn->setText(QString::fromUtf8(m.t));

        // Warna menurut jenis pesan
        const QString title = mb->windowTitle().toLower();
        const bool success = title.contains("sukses") || title.contains("berhasil");
        QColor tone("#6366f1");
        switch (mb->icon()) {
            case QMessageBox::Question:    tone = QColor("#6366f1"); break;
            case QMessageBox::Warning:     tone = QColor("#f59e0b"); break;
            case QMessageBox::Critical:    tone = QColor("#ef4444"); break;
            case QMessageBox::Information: tone = success ? QColor("#10b981") : QColor("#3b82f6"); break;
            default: break;
        }
        if (mb->icon() != QMessageBox::NoIcon)
            mb->setIconPixmap(makeMsgIcon(mb->icon(), tone, success));

        const auto mix = [&](double k) {       // campur warna dengan putih
            return QColor::fromRgbF(1 - (1 - tone.redF()) * k, 1 - (1 - tone.greenF()) * k,
                                    1 - (1 - tone.blueF()) * k).name();
        };
        mb->setStyleSheet(QString(
            "QMessageBox { background: qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 %1, stop:0.45 #ffffff, stop:1 #ffffff);"
            " border-top: 5px solid %2; }"
            "QMessageBox QLabel { background: transparent; color: #1e293b; }")
            .arg(mix(0.14), tone.name()));

        const QString primary = QString(
            "QPushButton { background: qlineargradient(x1:0,y1:0,x2:1,y2:0, stop:0 %1, stop:1 %2);"
            " color: white; border: none; border-radius: 10px; min-width: 96px; min-height: 38px;"
            " font-weight: 700; font-size: 13px; padding: 0 22px; }"
            "QPushButton:hover { background: %2; }").arg(tone.lighter(112).name(), tone.darker(112).name());
        const QString secondary =
            "QPushButton { background: white; color: #475569; border: 1px solid #cbd5e1; border-radius: 10px;"
            " min-width: 96px; min-height: 38px; font-weight: 600; font-size: 13px; padding: 0 22px; }"
            "QPushButton:hover { background: #f1f5f9; }";

        for (auto *btn : mb->findChildren<QPushButton*>()) {
            btn->setCursor(Qt::PointingHandCursor);
            const auto role = mb->buttonRole(btn);
            const bool isPrimary = role == QMessageBox::AcceptRole || role == QMessageBox::YesRole;
            btn->setStyleSheet(isPrimary ? primary : secondary);
        }
        mb->adjustSize();
        return QObject::eventFilter(o, e);
    }
};

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("RentalMotorKito");
    app.setWindowIcon(QIcon(":/resources/logo.png"));

    // --- GLOBAL STYLESHEET (Berlaku untuk seluruh aplikasi) ---
    app.setStyleSheet(R"(
        /* Styling untuk Tabel */
        QTableWidget {
            background: white;
            border: 1px solid #e2e8f0;
            border-radius: 12px;
            gridline-color: transparent;
            font-size: 13px;
            selection-background-color: #dbeafe;
            selection-color: #1e3a8a;
        }
        QHeaderView::section {
            background: #f8fafc;
            padding: 14px;
            border: none;
            border-bottom: 1px solid #e2e8f0;
            font-weight: 600;
            color: #475569;
            font-size: 12px;
            text-transform: uppercase;
        }
        QTableWidget::item {
            padding: 12px;
            border-bottom: 1px solid #f1f5f9;
        }

        /* Styling untuk Input Form (QLineEdit, QComboBox, dll) */
        QLineEdit, QComboBox, QSpinBox, QDoubleSpinBox, QDateTimeEdit {
            background: white;
            border: 1px solid #cbd5e1;
            border-radius: 8px;
            padding: 8px 12px;
            font-size: 13px;
            color: #0f172a;
        }
        QLineEdit:focus, QComboBox:focus, QSpinBox:focus, QDateTimeEdit:focus {
            border: 2px solid #3b82f6;
        }

        /* Styling untuk Tombol Utama */
        QPushButton {
            border-radius: 8px;
            font-weight: 600;
            font-size: 13px;
        }
    )");

    // --- Kotak pesan (QMessageBox) yang lebih rapi ---
    app.setStyleSheet(app.styleSheet() + R"(
        QMessageBox { background: white; }
        QMessageBox QLabel { color: #1e293b; font-size: 13px; background: transparent; }
        QLabel#qt_msgbox_label { min-width: 360px; padding: 4px 6px; }
        QMessageBox QPushButton {
            min-width: 92px; min-height: 36px; padding: 0 18px;
            background: #f1f5f9; color: #334155; border: 1px solid #cbd5e1;
            border-radius: 10px; font-weight: 600; font-size: 13px; }
        QMessageBox QPushButton:hover { background: #e2e8f0; }
        QMessageBox QPushButton:default { background: #2563eb; color: white; border: none; }
        QMessageBox QPushButton:default:hover { background: #1d4ed8; }
    )");
    // --- Penyempurnaan tampilan global: scrollbar tipis, hover, dropdown, tooltip ---
    app.setStyleSheet(app.styleSheet() + R"(
        QToolTip { background: #0f172a; color: white; border: none; padding: 6px 10px; border-radius: 6px; }

        QScrollBar:vertical { background: transparent; width: 10px; margin: 2px; }
        QScrollBar::handle:vertical { background: #cbd5e1; border-radius: 4px; min-height: 36px; }
        QScrollBar::handle:vertical:hover { background: #94a3b8; }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
        QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: transparent; }
        QScrollBar:horizontal { background: transparent; height: 10px; margin: 2px; }
        QScrollBar::handle:horizontal { background: #cbd5e1; border-radius: 4px; min-width: 36px; }
        QScrollBar::handle:horizontal:hover { background: #94a3b8; }
        QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0; }
        QScrollBar::add-page:horizontal, QScrollBar::sub-page:horizontal { background: transparent; }

        QLineEdit:hover, QComboBox:hover, QSpinBox:hover, QDoubleSpinBox:hover, QDateTimeEdit:hover {
            border: 1px solid #93c5fd; }
        QTextEdit { background: white; border: 1px solid #cbd5e1; border-radius: 8px;
            padding: 8px; font-size: 13px; color: #0f172a; }
        QTextEdit:hover { border: 1px solid #93c5fd; }
        QTextEdit:focus { border: 2px solid #3b82f6; }
        QComboBox QAbstractItemView { background: white; border: 1px solid #e2e8f0; border-radius: 8px;
            selection-background-color: #e0e7ff; selection-color: #1e1b4b; padding: 4px; outline: 0; }
        QTableWidget::item:hover { background: #eef2ff; }
    )");
    app.installEventFilter(new MsgBoxPolish(&app));

    if (!Database::instance().init()) {
        QMessageBox::critical(nullptr, "Koneksi Database Gagal",
                              Database::instance().lastError());
        return -1;
    }

    // Fitur tambahan: login admin (tabel admin dibuat otomatis)
    if (!LoginDialog::ensureTable()) {
        QMessageBox::critical(nullptr, "Database", "Gagal menyiapkan tabel admin.");
        return -1;
    }
    // Jangan keluar otomatis saat dialog login ditutup (sebelum jendela utama tampil)
    app.setQuitOnLastWindowClosed(false);
    LoginDialog login;
    if (login.exec() != QDialog::Accepted)
        return 0;

    // Foto motor otomatis dari folder foto_motor (di samping RentalMotor.exe) untuk motor yang belum punya foto
    MotorImage::seedFromFolder(QCoreApplication::applicationDirPath() + "/foto_motor");

    // Kosongkan cache foto sebelum QApplication dihancurkan (hindari crash saat keluar)
    QObject::connect(&app, &QCoreApplication::aboutToQuit, []{ MotorImage::cache().clear(); });

    MainWindow w(login.username());
    w.show();
    app.setQuitOnLastWindowClosed(true);
    return app.exec();
}
