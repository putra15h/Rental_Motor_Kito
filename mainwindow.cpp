#include "mainwindow.h"
#include "dashboardwidget.h"
#include "motorwidget.h"
#include "rentalwidget.h"
#include "pengembalianwidget.h"
#include "laporanwidget.h"
#include "gpswidget.h"
#include "logindialog.h"
#include "exporthelper.h"
#include <QMenuBar>
#include <QMenu>
#include <QAction>
#include <QApplication>

#include <QWidget>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QStackedWidget>
#include <QFrame>
#include <QPropertyAnimation>
#include <QGraphicsOpacityEffect>
#include <QScrollArea>
#include <QScrollBar>
#include <QEvent>
#include <QLayout>
#include <QPixmap>
#include <QIcon>

// Pastikan tinggi halaman selalu cukup untuk seluruh isinya (termasuk label yang membungkus teks),
// sehingga scroll bisa turun sampai elemen paling bawah terlihat penuh.
class PageFitFilter : public QObject
{
public:
    using QObject::QObject;
protected:
    bool eventFilter(QObject *obj, QEvent *ev) override
    {
        if (ev->type() == QEvent::Resize || ev->type() == QEvent::LayoutRequest) {
            auto *w = qobject_cast<QWidget*>(obj);
            QLayout *l = w ? w->layout() : nullptr;
            if (l) {
                const int need = l->hasHeightForWidth()
                    ? l->totalHeightForWidth(w->width())
                    : l->totalMinimumSize().height();
                if (need > 0 && w->minimumHeight() != need)
                    w->setMinimumHeight(need);
            }
        }
        return QObject::eventFilter(obj, ev);
    }
};

// Bungkus halaman dengan area scroll supaya isi halaman bisa diturunkan ke bawah
static QScrollArea* wrapScroll(QWidget *page)
{
    auto *sa = new QScrollArea;
    sa->setWidgetResizable(true);
    sa->setFrameShape(QFrame::NoFrame);
    sa->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    sa->setStyleSheet(
        "QScrollArea { background: transparent; border: none; }"
        "QScrollBar:vertical { background: transparent; width: 12px; margin: 2px; }"
        "QScrollBar::handle:vertical { background: #cbd5e1; border-radius: 5px; min-height: 40px; }"
        "QScrollBar::handle:vertical:hover { background: #94a3b8; }"
        "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }"
        "QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: transparent; }");
    // Latar halaman dilukis oleh viewport (bukan lewat stylesheet yang menurun ke semua label)
    QPalette pal = sa->viewport()->palette();
    pal.setColor(QPalette::Window, QColor("#f1f5f9"));
    sa->viewport()->setPalette(pal);
    sa->viewport()->setAutoFillBackground(true);
    sa->setWidget(page);
    page->installEventFilter(new PageFitFilter(page));
    sa->verticalScrollBar()->setSingleStep(48);   // roda mouse lebih terasa
    return sa;
}

MainWindow::MainWindow(const QString &user, QWidget *parent) : QMainWindow(parent), m_user(user)
{
    setWindowTitle("Kito Rental Motor");
    setWindowIcon(QIcon(":/resources/logo.png"));
    resize(1280, 800);
    setupUi();
    setupMenu();
}

void MainWindow::setupMenu()
{
    auto *alat = menuBar()->addMenu("&Alat");
    alat->addAction("Ekspor Data Motor (CSV)...", this, [this]{
        ExportHelper::exportQueryToCsv(this,
            "SELECT id, nama, plat, tahun, harga_sewa, status FROM motor ORDER BY id", "data_motor");
    });
    alat->addAction("Ekspor Data Penyewaan (CSV)...", this, [this]{
        ExportHelper::exportQueryToCsv(this,
            "SELECT * FROM vw_PenyewaanDetail", "data_penyewaan");
    });

    auto *akun = menuBar()->addMenu(m_user.isEmpty() ? "&Akun" : QString("&Akun (%1)").arg(m_user));
    akun->addAction("Ganti Password...", this, [this]{
        if (!m_user.isEmpty()) LoginDialog::changePassword(this, m_user);
    });
    akun->addSeparator();
    akun->addAction("Keluar", this, []{ qApp->quit(); });
}

QPushButton* MainWindow::createNavButton(const QString& text, const QString& icon)
{
    QPushButton *btn;
    if (icon.startsWith(":/")) {
        btn = new QPushButton("  " + text);
        btn->setIcon(QIcon(icon));
        btn->setIconSize(QSize(28, 18));
    } else {
        btn = new QPushButton(QString("%1  %2").arg(icon, text));
    }
    btn->setCheckable(true);
    btn->setCursor(Qt::PointingHandCursor);
    btn->setMinimumHeight(48);
    btn->setStyleSheet(R"(
        QPushButton {
            text-align: left;
            padding-left: 20px;
            border: none;
            background: transparent;
            color: #94a3b8;
            font-size: 14px;
            font-weight: 500;
            border-radius: 8px;
            margin: 4px 12px;
        }
        QPushButton:hover { background: #1e293b; color: #f1f5f9; }
        QPushButton:checked { background: qlineargradient(x1:0,y1:0,x2:1,y2:0, stop:0 #2563eb, stop:1 #7c3aed); color: white; font-weight: bold; }
    )");
    return btn;
}

void MainWindow::setupUi()
{
    auto *central = new QWidget;
    auto *mainLayout = new QHBoxLayout(central);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // ===== SIDEBAR =====
    auto *sidebar = new QFrame;
    sidebar->setFixedWidth(260);
    sidebar->setObjectName("sidebar");
    sidebar->setStyleSheet("#sidebar { background: #0f172a; border-right: 1px solid #1e293b; }");
    auto *sideLayout = new QVBoxLayout(sidebar);
    sideLayout->setContentsMargins(0, 0, 0, 0);
    sideLayout->setSpacing(0);

    // ----- Logo + nama brand -----
    auto *logoBox = new QWidget;
    logoBox->setStyleSheet("background: transparent;");
    auto *logoRow = new QHBoxLayout(logoBox);
    logoRow->setContentsMargins(20, 28, 20, 0);
    logoRow->setSpacing(12);

    QPixmap logoPix(":/resources/logo.png");
    logoPix = logoPix.scaled(112, 112, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    logoPix.setDevicePixelRatio(2.0);          // tampil 56x56 px, tetap tajam di layar HiDPI
    auto *logoImg = new QLabel;
    logoImg->setPixmap(logoPix);
    logoImg->setFixedSize(56, 56);
    logoImg->setStyleSheet("background: transparent;");

    auto *brandCol = new QVBoxLayout;
    brandCol->setSpacing(0);
    auto *brandName = new QLabel("KITO");
    brandName->setStyleSheet("color: white; font-size: 26px; font-weight: 800; "
                             "letter-spacing: 3px; background: transparent;");
    auto *brandSub = new QLabel("RENTAL MOTOR");
    brandSub->setStyleSheet("color: #60a5fa; font-size: 11px; font-weight: 700; "
                            "letter-spacing: 3px; background: transparent;");
    brandCol->addWidget(brandName);
    brandCol->addWidget(brandSub);

    logoRow->addWidget(logoImg);
    logoRow->addLayout(brandCol, 1);
    sideLayout->addWidget(logoBox);

    // ----- Slogan di bawah logo -----
    auto *slogan = new QLabel("Sewa Mudah, Perjalanan Lancar");
    slogan->setWordWrap(true);
    slogan->setStyleSheet("color: #94a3b8; font-size: 12px; font-style: italic; "
                          "padding: 12px 22px 22px 22px; background: transparent;");
    sideLayout->addWidget(slogan);

    auto *divider = new QFrame;
    divider->setFixedHeight(1);
    divider->setStyleSheet("background: #1e293b; margin: 0 20px;");
    sideLayout->addWidget(divider);

    // ----- Menu navigasi (diturunkan ke bawah logo, dan bisa di-scroll) -----
    auto *navHost = new QWidget;
    navHost->setStyleSheet("background: transparent;");
    auto *navContainer = new QVBoxLayout(navHost);
    navContainer->setContentsMargins(0, 28, 0, 10);
    navContainer->setSpacing(2);

    auto *menuLabel = new QLabel("MENU UTAMA");
    menuLabel->setStyleSheet("color: #475569; font-size: 11px; font-weight: 700; "
                             "letter-spacing: 2px; padding: 0 24px 8px 24px; background: transparent;");
    navContainer->addWidget(menuLabel);

    auto *btnDash = createNavButton("Dashboard", "📊");
    auto *btnMotor = createNavButton("Data Motor", ":/resources/motor_icon_white.png");
    auto *btnRental = createNavButton("Penyewaan", "📝");
    auto *btnKembali = createNavButton("Pengembalian", "↩️");
    auto *btnLaporan = createNavButton("Laporan Bulanan", "📈");
    auto *btnGps = createNavButton("Pelacakan GPS", "📍");

    m_navButtons << btnDash << btnMotor << btnRental << btnKembali << btnLaporan << btnGps;
    for (auto *b : m_navButtons) navContainer->addWidget(b);
    navContainer->addStretch();

    auto *navScroll = new QScrollArea;
    navScroll->setWidgetResizable(true);
    navScroll->setFrameShape(QFrame::NoFrame);
    navScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    navScroll->setStyleSheet(
        "QScrollArea { background: transparent; border: none; }"
        "QScrollBar:vertical { background: transparent; width: 8px; margin: 2px; }"
        "QScrollBar::handle:vertical { background: #334155; border-radius: 3px; min-height: 30px; }"
        "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }");
    navScroll->setWidget(navHost);
    sideLayout->addWidget(navScroll, 1);

    auto *versionLabel = new QLabel("v1.1.0 • Kito Rental Motor");
    versionLabel->setStyleSheet("color: #475569; font-size: 11px; padding: 20px;");
    versionLabel->setAlignment(Qt::AlignCenter);
    sideLayout->addWidget(versionLabel);

    mainLayout->addWidget(sidebar);

    // ===== CONTENT =====
    auto *contentWrap = new QWidget;
    contentWrap->setObjectName("contentWrap");
    contentWrap->setStyleSheet("#contentWrap { background: #f1f5f9; }");
    auto *contentLayout = new QVBoxLayout(contentWrap);
    contentLayout->setContentsMargins(0, 0, 0, 0);

    m_stack = new QStackedWidget;
    auto *dashboard = new DashboardWidget;
    auto *motor = new MotorWidget;
    auto *rental = new RentalWidget;
    auto *kembali = new PengembalianWidget;
    auto *laporan = new LaporanWidget;
    auto *gps = new GpsWidget;

    m_stack->addWidget(wrapScroll(dashboard));
    m_stack->addWidget(wrapScroll(motor));
    m_stack->addWidget(wrapScroll(rental));
    m_stack->addWidget(wrapScroll(kembali));
    m_stack->addWidget(wrapScroll(laporan));
    m_stack->addWidget(wrapScroll(gps));

    contentLayout->addWidget(m_stack);
    mainLayout->addWidget(contentWrap, 1);
    setCentralWidget(central);

    // ===== FUNGSI ANIMASI TRANSISI =====
    auto switchPageWithAnimation = [=](int index, QPushButton* activeBtn) {
        if (m_stack->currentIndex() == index) return; // Jangan animasi jika masih di halaman yang sama

        m_stack->setCurrentIndex(index);
        for (auto *b : m_navButtons) b->setChecked(b == activeBtn);

        // Siapkan efek transisi
        QWidget *currentPage = m_stack->currentWidget();
        auto *effect = new QGraphicsOpacityEffect(currentPage);
        currentPage->setGraphicsEffect(effect);

        auto *animation = new QPropertyAnimation(effect, "opacity", currentPage);
        animation->setDuration(300); // 300 milidetik
        animation->setStartValue(0.0); // Mulai dari transparan
        animation->setEndValue(1.0);   // Menjadi terlihat penuh
        animation->setEasingCurve(QEasingCurve::OutCubic); // Gerakan halus

        // Hapus efek setelah selesai agar tidak membebani memori
        connect(animation, &QPropertyAnimation::finished, currentPage, [currentPage](){
            currentPage->setGraphicsEffect(nullptr);
        });
        animation->start(QAbstractAnimation::DeleteWhenStopped);
    };

    // ===== SIGNALS =====
    connect(btnDash, &QPushButton::clicked, this, [=]{
        switchPageWithAnimation(0, btnDash); dashboard->refresh();
    });
    connect(btnMotor, &QPushButton::clicked, this, [=]{
        switchPageWithAnimation(1, btnMotor); motor->refresh();
    });
    connect(btnRental, &QPushButton::clicked, this, [=]{
        switchPageWithAnimation(2, btnRental); rental->refresh();
    });
    connect(btnKembali, &QPushButton::clicked, this, [=]{
        switchPageWithAnimation(3, btnKembali); kembali->refresh();
    });
    connect(btnLaporan, &QPushButton::clicked, this, [=]{
        switchPageWithAnimation(4, btnLaporan); laporan->refresh();
    });

    connect(btnGps, &QPushButton::clicked, this, [=]{
        switchPageWithAnimation(5, btnGps); gps->refresh();
    });

    btnDash->setChecked(true);
    dashboard->refresh();
}
