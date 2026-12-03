#include "dashboardwidget.h"
#include "database.h"
#include "pagestyle.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPixmap>
#include <QFrame>
#include <QSqlQuery>
#include <QLocale>
#include <QGridLayout>
#include <QGraphicsDropShadowEffect>
#include <QDate>
#include <QDateTime>
#include <QTableWidget>
#include <QHeaderView>

// Include standar Qt 6 untuk Charts (Gunakan <QtCharts/...>)
#include <QtCharts/QChartView>
#include <QtCharts/QBarSeries>
#include <QtCharts/QBarSet>
#include <QtCharts/QBarCategoryAxis>
#include <QtCharts/QValueAxis>

// TIDAK PERLU using namespace QtCharts;

DashboardWidget::DashboardWidget(QWidget *parent) : QWidget(parent)
{
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(40, 35, 40, 35);
    mainLayout->setSpacing(24);

    mainLayout->addWidget(PageStyle::banner("📊", "Dashboard",
        "Ringkasan performa Kito Rental Motor Anda hari ini.", "#2563eb", "#7c3aed"));

    auto *cardsLayout = new QGridLayout;
    cardsLayout->setSpacing(20);

    auto *cardMotor = createStatCard("Total Armada", ":/resources/motor_icon_white.png", "#3b82f6", "#1d4ed8", m_lblTotalMotor);
    auto *cardTersedia = createStatCard("Siap Disewa", "✅", "#22c55e", "#15803d", m_lblTersedia);
    auto *cardDisewa = createStatCard("Sedang Disewa", "⏳", "#f59e0b", "#ea580c", m_lblDisewa);
    auto *cardTransaksi = createStatCard("Total Transaksi", "📄", "#a855f7", "#6d28d9", m_lblTransaksi);
    auto *cardPendapatan = createStatCard("Pendapatan", "💰", "#f43f5e", "#be123c", m_lblPendapatan);

    cardsLayout->addWidget(cardMotor, 0, 0);
    cardsLayout->addWidget(cardTersedia, 0, 1);
    cardsLayout->addWidget(cardDisewa, 0, 2);
    cardsLayout->addWidget(cardTransaksi, 1, 0);
    cardsLayout->addWidget(cardPendapatan, 1, 1, 1, 2);   // lebar 2 kolom

    mainLayout->addLayout(cardsLayout);

    // ===== BAGIAN GRAFIK =====
    auto *chartFrame = new QFrame;
    chartFrame->setObjectName("chartFrame");
    chartFrame->setStyleSheet("#chartFrame { background: white; border-radius: 16px; "
                              "border: 1px solid #e2e8f0; border-top: 5px solid #6366f1; }");
    auto *chartLayout = new QVBoxLayout(chartFrame);
    chartLayout->setContentsMargins(20, 20, 20, 20);

    auto *lblChart = new QLabel("📈  Tren Penyewaan (7 Hari Terakhir)");
    lblChart->setStyleSheet("font-size: 16px; font-weight: 700; color: #3730a3; border: none;");
    chartLayout->addWidget(lblChart);

    m_chartView = new QChartView;
    m_chartView->setRenderHint(QPainter::Antialiasing);
    m_chartView->setStyleSheet("background: transparent;");
    chartLayout->addWidget(m_chartView);

    chartFrame->setMinimumHeight(340);
    mainLayout->addWidget(chartFrame);

    // ===== TRANSAKSI TERBARU =====
    auto *recentFrame = new QFrame;
    recentFrame->setObjectName("recentFrame");
    recentFrame->setStyleSheet("#recentFrame { background: white; border-radius: 16px; "
                               "border: 1px solid #e2e8f0; border-top: 5px solid #f43f5e; }");
    auto *recentLayout = new QVBoxLayout(recentFrame);
    recentLayout->setContentsMargins(20, 20, 20, 20);
    recentLayout->setSpacing(12);

    auto *lblRecent = new QLabel("🧾  Transaksi Terbaru");
    lblRecent->setStyleSheet("font-size: 16px; font-weight: 700; color: #9f1239; border: none;");
    recentLayout->addWidget(lblRecent);

    m_recent = new QTableWidget;
    m_recent->setColumnCount(5);
    m_recent->setHorizontalHeaderLabels({"No. Transaksi", "Penyewa", "Motor", "Total", "Status"});
    m_recent->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_recent->verticalHeader()->setVisible(false);
    m_recent->setSelectionMode(QAbstractItemView::NoSelection);
    m_recent->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_recent->setMinimumHeight(260);
    m_recent->setAlternatingRowColors(true);
    m_recent->setStyleSheet(PageStyle::tableStyle("#ffe4e6", "#9f1239", "#fff1f2", "#fecdd3"));
    recentLayout->addWidget(m_recent);

    mainLayout->addWidget(recentFrame);
    mainLayout->addStretch();

    refresh();
}

QWidget* DashboardWidget::createStatCard(const QString& title, const QString& icon,
                                         const QString& color1, const QString& color2, QLabel*& valueLabel)
{
    auto *card = new QFrame;
    card->setObjectName("statCard");
    card->setStyleSheet(QString("#statCard { background: qlineargradient(x1:0,y1:0,x2:1,y2:1, "
                                "stop:0 %1, stop:1 %2); border-radius: 18px; border: none; }")
                            .arg(color1, color2));
    card->setMinimumHeight(140);

    auto *shadow = new QGraphicsDropShadowEffect(this);
    shadow->setBlurRadius(24);
    shadow->setColor(QColor(0, 0, 0, 45));
    shadow->setOffset(0, 6);
    card->setGraphicsEffect(shadow);

    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(24, 20, 24, 20);
    layout->setSpacing(12);

    auto *top = new QHBoxLayout;
    top->setSpacing(10);

    auto *lblIcon = new QLabel;
    if (icon.startsWith(":/"))
        lblIcon->setPixmap(QPixmap(icon).scaledToWidth(30, Qt::SmoothTransformation));
    else
        lblIcon->setText(icon);
    lblIcon->setStyleSheet("font-size: 24px; background: rgba(255,255,255,0.25); "
                           "border-radius: 12px; border: none;");
    lblIcon->setFixedSize(46, 46);
    lblIcon->setAlignment(Qt::AlignCenter);

    auto *lblTitle = new QLabel(title);
    lblTitle->setStyleSheet("color: white; font-size: 15px; font-weight: 700; "
                            "background: transparent; border: none;");
    lblTitle->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);   // judul kartu rata kiri
    lblTitle->setContentsMargins(4, 0, 0, 0);

    top->addWidget(lblIcon);
    top->addWidget(lblTitle, 1);

    valueLabel = new QLabel("0");
    valueLabel->setStyleSheet("color: white; font-size: 34px; font-weight: 800; "
                              "background: transparent; border: none;");

    layout->addLayout(top);
    layout->addWidget(valueLabel);

    return card;
}

void DashboardWidget::refresh()
{
    QSqlQuery q(Database::instance().db());

    q.exec("SELECT COUNT(*) FROM motor");
    if (q.next()) m_lblTotalMotor->setText(q.value(0).toString());

    q.exec("SELECT COUNT(*) FROM motor WHERE status='Tersedia'");
    if (q.next()) m_lblTersedia->setText(q.value(0).toString());

    q.exec("SELECT COUNT(*) FROM motor WHERE status='Disewa'");
    if (q.next()) m_lblDisewa->setText(q.value(0).toString());

    q.exec("SELECT COUNT(*) FROM penyewaan");
    if (q.next()) m_lblTransaksi->setText(q.value(0).toString());

    q.exec("SELECT COALESCE(SUM(total),0) FROM penyewaan");
    if (q.next()) {
        double total = q.value(0).toDouble();
        m_lblPendapatan->setText("Rp " + QLocale(QLocale::Indonesian).toString(total, 'f', 0));
    }

    updateChart();
    updateRecent();
}

void DashboardWidget::updateRecent()
{
    QSqlQuery q(Database::instance().db());
    q.exec("SELECT TOP 8 p.no_transaksi, p.penyewa, m.nama + ' - ' + m.plat, p.total, p.status "
           "FROM penyewaan p JOIN motor m ON m.id = p.motor_id "
           "ORDER BY p.id DESC");

    QLocale loc(QLocale::Indonesian);
    m_recent->setRowCount(0);
    int row = 0;
    while (q.next()) {
        m_recent->insertRow(row);
        m_recent->setItem(row, 0, new QTableWidgetItem(q.value(0).toString()));
        m_recent->setItem(row, 1, new QTableWidgetItem(q.value(1).toString()));
        m_recent->setItem(row, 2, new QTableWidgetItem(q.value(2).toString()));
        m_recent->setItem(row, 3, new QTableWidgetItem("Rp " + loc.toString(q.value(3).toDouble(), 'f', 0)));

        auto *st = new QTableWidgetItem(q.value(4).toString());
        st->setForeground(q.value(4).toString() == "Aktif" ? QColor("#dc2626") : QColor("#16a34a"));
        m_recent->setItem(row, 4, st);
        row++;
    }
}

void DashboardWidget::updateChart()
{
    if (m_chartView->chart()) {
        delete m_chartView->chart();
    }

    // Di Qt 6, class ini otomatis berada di global namespace
    auto *series = new QBarSeries();
    auto *set = new QBarSet("Transaksi");
    set->setColor(QColor("#6366f1"));

    QStringList categories;
    QSqlQuery q(Database::instance().db());

    q.exec(R"(
        WITH dates(d) AS (
            SELECT CAST(DATEADD(DAY, -6, GETDATE()) AS DATE)
            UNION ALL
            SELECT DATEADD(DAY, 1, d) FROM dates WHERE d < CAST(GETDATE() AS DATE)
        )
        SELECT dates.d, COUNT(p.id)
        FROM dates
        LEFT JOIN penyewaan p ON CAST(p.tgl_sewa AS DATE) = dates.d
        GROUP BY dates.d
        ORDER BY dates.d
    )");

    while (q.next()) {
        QDate tgl = q.value(0).toDate();
        categories << tgl.toString("dd MMM");
        *set << q.value(1).toInt();
    }

    series->append(set);

    auto *chart = new QChart();
    chart->addSeries(series);
    chart->setTitle("");
    chart->setAnimationOptions(QChart::SeriesAnimations);
    chart->legend()->setVisible(false);
    chart->setBackgroundRoundness(0);
    chart->setBackgroundBrush(Qt::transparent);

    auto *axisX = new QBarCategoryAxis();
    axisX->append(categories);
    chart->addAxis(axisX, Qt::AlignBottom);
    series->attachAxis(axisX);

    auto *axisY = new QValueAxis();
    axisY->setLabelFormat("%d");
    axisY->setTickCount(5);
    chart->addAxis(axisY, Qt::AlignLeft);
    series->attachAxis(axisY);

    axisX->setLabelsColor(QColor("#64748b"));
    axisY->setLabelsColor(QColor("#64748b"));
    axisX->setGridLineVisible(false);
    axisY->setGridLineColor(QColor("#f1f5f9"));

    m_chartView->setChart(chart);
}