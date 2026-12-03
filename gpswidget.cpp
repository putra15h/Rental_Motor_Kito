#include "gpswidget.h"
#include "mapwidget.h"
#include "database.h"
#include "pagestyle.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QTableWidget>
#include <QHeaderView>
#include <QPushButton>
#include <QCheckBox>
#include <QLabel>
#include <QFrame>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QMessageBox>
#include <QSqlQuery>
#include <QSqlError>
#include <QTimer>
#include <QDesktopServices>
#include <QUrl>
#include <QRandomGenerator>
#include <QLocale>
#include <QtMath>
#include <cmath>
#include <algorithm>

namespace {
const QColor kWarnaTersedia("#16a34a");
const QColor kWarnaDisewa("#f59e0b");

QPushButton* makeButton(const QString& text, const QString& bg, const QString& hover)
{
    auto *b = new QPushButton(text);
    b->setMinimumHeight(40);
    b->setCursor(Qt::PointingHandCursor);
    b->setStyleSheet(QString("QPushButton { background: %1; color: white; border: none; "
                             "border-radius: 8px; padding: 0 16px; font-weight: 600; }"
                             "QPushButton:hover { background: %2; }").arg(bg, hover));
    return b;
}
} // namespace

GpsWidget::GpsWidget(QWidget *parent) : QWidget(parent)
{
    setupUi();

    m_timerRefresh = new QTimer(this);
    m_timerRefresh->setInterval(5000);
    connect(m_timerRefresh, &QTimer::timeout, this, &GpsWidget::refresh);

    m_timerSim = new QTimer(this);
    m_timerSim->setInterval(3000);
    connect(m_timerSim, &QTimer::timeout, this, &GpsWidget::stepSimulasi);

    refresh();
}

void GpsWidget::setupUi()
{
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(30, 25, 30, 25);
    mainLayout->setSpacing(16);

    mainLayout->addWidget(PageStyle::banner("📍", "Pelacakan GPS",
        "Pantau posisi seluruh motor secara langsung di peta. Data diperbarui otomatis setiap 5 detik.",
        "#0d9488", "#2563eb"));

    // ===== TOOLBAR =====
    auto *toolbar = new QHBoxLayout;
    toolbar->setSpacing(10);

    auto *btnReload = makeButton("🔄  Muat Ulang", "#2563eb", "#1d4ed8");
    auto *btnUpdate = makeButton("📍  Perbarui Lokasi", "#16a34a", "#15803d");
    m_btnSim = makeButton("🛰  Mulai Simulasi", "#7c3aed", "#6d28d9");
    m_btnSim->setCheckable(true);
    m_btnSim->setToolTip("Menggerakkan motor berstatus 'Disewa' secara acak untuk uji coba tampilan GPS.");
    m_btnSim->setStyleSheet(m_btnSim->styleSheet() +
                            "QPushButton:checked { background: #dc2626; }");
    auto *btnGmaps = makeButton("🗺  Google Maps", "#475569", "#334155");
    auto *btnFit = makeButton("🎯  Lihat Semua", "#0891b2", "#0e7490");

    m_chkRute = new QCheckBox("Tampilkan rute");
    m_chkRute->setChecked(true);
    m_chkRute->setStyleSheet("QCheckBox { color: #334155; font-weight: 600; font-size: 13px; }");

    toolbar->addWidget(btnReload);
    toolbar->addWidget(btnUpdate);
    toolbar->addWidget(m_btnSim);
    toolbar->addWidget(btnGmaps);
    toolbar->addWidget(btnFit);
    toolbar->addSpacing(6);
    toolbar->addWidget(m_chkRute);
    toolbar->addStretch();
    mainLayout->addLayout(toolbar);

    m_lblInfo = new QLabel;
    m_lblInfo->setStyleSheet("color: #7c3aed; font-size: 12px; font-weight: 600;");
    m_lblInfo->hide();
    mainLayout->addWidget(m_lblInfo);

    // ===== ISI: tabel (kiri) + peta (kanan) =====
    auto *body = new QHBoxLayout;
    body->setSpacing(18);

    auto *leftCard = new QFrame;
    leftCard->setObjectName("gpsLeft");
    leftCard->setStyleSheet("#gpsLeft { background: white; border-radius: 16px; border: 1px solid #e2e8f0; }");
    leftCard->setFixedWidth(440);
    auto *leftLayout = new QVBoxLayout(leftCard);
    leftLayout->setContentsMargins(16, 16, 16, 16);
    leftLayout->setSpacing(10);

    auto *lblList = new QLabel("Daftar Motor");
    lblList->setStyleSheet(PageStyle::sectionTitle("#0d9488"));
    leftLayout->addWidget(lblList);

    m_table = new QTableWidget;
    m_table->setColumnCount(6);
    m_table->setHorizontalHeaderLabels({"ID", "Motor", "Plat", "Status", "Kec.", "Update"});
    m_table->setColumnHidden(0, true);
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_table->verticalHeader()->setVisible(false);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(true);
    m_table->setMinimumHeight(260);
    m_table->setStyleSheet(PageStyle::tableStyle("#ccfbf1", "#115e59", "#f0fdfa", "#99f6e4"));
    leftLayout->addWidget(m_table, 1);

    m_lblDetail = new QLabel("Pilih motor untuk melihat detail lokasi.");
    m_lblDetail->setWordWrap(true);
    m_lblDetail->setStyleSheet("color: #334155; font-size: 12px; background: #f1f5f9; "
                               "border: none; border-radius: 8px; padding: 10px;");
    leftLayout->addWidget(m_lblDetail);

    auto *rightCard = new QFrame;
    rightCard->setObjectName("gpsRight");
    rightCard->setStyleSheet("#gpsRight { background: white; border-radius: 16px; border: 1px solid #e2e8f0; }");
    auto *rightLayout = new QVBoxLayout(rightCard);
    rightLayout->setContentsMargins(12, 12, 12, 12);
    rightLayout->setSpacing(8);

    auto *legend = new QLabel("<span style='color:#16a34a;'>●</span> Tersedia &nbsp;&nbsp; "
                              "<span style='color:#f59e0b;'>●</span> Disewa &nbsp;&nbsp; "
                              "<span style='color:#2563eb;'>━</span> Rute motor terpilih");
    legend->setStyleSheet("color: #475569; font-size: 12px; border: none;");
    rightLayout->addWidget(legend);

    m_map = new MapWidget;
    m_map->setMinimumHeight(460);
    rightLayout->addWidget(m_map, 1);

    body->addWidget(leftCard);
    body->addWidget(rightCard, 1);
    mainLayout->addLayout(body, 1);

    // ===== SIGNAL =====
    connect(btnReload, &QPushButton::clicked, this, &GpsWidget::refresh);
    connect(btnUpdate, &QPushButton::clicked, this, &GpsWidget::onPerbaruiLokasi);
    connect(m_btnSim, &QPushButton::toggled, this, &GpsWidget::onToggleSimulasi);
    connect(btnGmaps, &QPushButton::clicked, this, &GpsWidget::onGoogleMaps);
    connect(btnFit, &QPushButton::clicked, this, [this]{ m_map->fitToMarkers(); });
    connect(m_table, &QTableWidget::itemSelectionChanged, this, &GpsWidget::onSelectionChanged);
    connect(m_chkRute, &QCheckBox::toggled, this, [this]{ loadTrack(); });

    connect(m_map, &MapWidget::markerClicked, this, [this](int id) {
        for (int r = 0; r < m_table->rowCount(); ++r) {
            if (m_table->item(r, 0)->text().toInt() == id) {
                m_table->selectRow(r);
                break;
            }
        }
    });
}

// --------------------------------------------------------------- lifecycle --

void GpsWidget::showEvent(QShowEvent *e)
{
    QWidget::showEvent(e);
    refresh();
    m_timerRefresh->start();

    if (!m_fitted) {
        m_fitted = true;
        QTimer::singleShot(100, this, [this]{ m_map->fitToMarkers(); });
    }
}

void GpsWidget::hideEvent(QHideEvent *e)
{
    QWidget::hideEvent(e);
    m_timerRefresh->stop();
    if (m_btnSim->isChecked())
        m_btnSim->setChecked(false);   // simulasi berhenti saat pindah halaman
}

// -------------------------------------------------------------------- data --

void GpsWidget::refresh()
{
    QSqlQuery q(Database::instance().db());
    if (!q.exec("SELECT m.id, m.nama, m.plat, m.status, "
                "       g.latitude, g.longitude, g.kecepatan, g.waktu_update "
                "FROM motor m LEFT JOIN gps_lokasi g ON g.motor_id = m.id "
                "ORDER BY m.nama")) {
        m_lblDetail->setText("Gagal memuat data GPS: " + q.lastError().text());
        return;
    }

    m_rows.clear();
    while (q.next()) {
        Row r;
        r.id = q.value(0).toInt();
        r.nama = q.value(1).toString();
        r.plat = q.value(2).toString();
        r.status = q.value(3).toString();
        r.hasLoc = !q.value(4).isNull() && !q.value(5).isNull();
        if (r.hasLoc) {
            r.lat = q.value(4).toDouble();
            r.lon = q.value(5).toDouble();
            r.kec = q.value(6).toDouble();
            r.waktu = q.value(7).toDateTime();
        }
        m_rows << r;
    }

    // --- isi tabel (tanpa memicu perpindahan peta) ---
    m_table->blockSignals(true);
    m_table->setRowCount(0);
    int selRow = -1;
    for (int i = 0; i < m_rows.size(); ++i) {
        const Row& r = m_rows[i];
        m_table->insertRow(i);
        m_table->setItem(i, 0, new QTableWidgetItem(QString::number(r.id)));
        m_table->setItem(i, 1, new QTableWidgetItem(r.nama));
        m_table->setItem(i, 2, new QTableWidgetItem(r.plat));

        auto *st = new QTableWidgetItem(r.status);
        st->setForeground(r.status == "Disewa" ? kWarnaDisewa : kWarnaTersedia);
        m_table->setItem(i, 3, st);

        m_table->setItem(i, 4, new QTableWidgetItem(
            r.hasLoc ? QString("%1 km/j").arg(r.kec, 0, 'f', 0) : "-"));
        m_table->setItem(i, 5, new QTableWidgetItem(
            r.hasLoc ? r.waktu.toString("dd/MM HH:mm:ss") : "Belum ada"));

        if (r.id == m_selectedId) selRow = i;
    }
    if (selRow >= 0) m_table->selectRow(selRow);
    m_table->blockSignals(false);

    updateMarkers();
    updateDetail();
    loadTrack();
}

const GpsWidget::Row* GpsWidget::selectedRow() const
{
    for (const Row& r : m_rows)
        if (r.id == m_selectedId) return &r;
    return nullptr;
}

void GpsWidget::updateMarkers()
{
    QList<MapWidget::Marker> markers;
    for (const Row& r : std::as_const(m_rows)) {
        if (!r.hasLoc) continue;
        MapWidget::Marker m;
        m.id = r.id;
        m.label = r.nama + " • " + r.plat;
        m.lat = r.lat;
        m.lon = r.lon;
        m.color = (r.status == "Disewa") ? kWarnaDisewa : kWarnaTersedia;
        m.selected = (r.id == m_selectedId);
        markers << m;
    }
    m_map->setMarkers(markers);
}

void GpsWidget::updateDetail()
{
    const Row *r = selectedRow();
    if (!r) {
        m_lblDetail->setText("Pilih motor untuk melihat detail lokasi.");
        return;
    }
    if (!r->hasLoc) {
        m_lblDetail->setText(QString("<b>%1</b> (%2)<br>Belum ada data GPS. "
                                     "Gunakan tombol <i>Perbarui Lokasi</i> untuk mengisi posisi awal.")
                                 .arg(r->nama, r->plat));
        return;
    }
    m_lblDetail->setText(QString("<b>%1</b> (%2) — %3<br>"
                                 "Koordinat: %4, %5<br>"
                                 "Kecepatan: %6 km/jam • Update: %7")
                             .arg(r->nama, r->plat, r->status)
                             .arg(r->lat, 0, 'f', 6).arg(r->lon, 0, 'f', 6)
                             .arg(r->kec, 0, 'f', 0)
                             .arg(r->waktu.toString("dd/MM/yyyy HH:mm:ss")));
}

void GpsWidget::loadTrack()
{
    if (!m_chkRute->isChecked() || m_selectedId < 0) {
        m_map->setTrack({});
        return;
    }

    QSqlQuery q(Database::instance().db());
    q.prepare("SELECT TOP 100 latitude, longitude FROM gps_riwayat "
              "WHERE motor_id = ? ORDER BY waktu DESC, id DESC");
    q.addBindValue(m_selectedId);

    QList<QPointF> pts;
    if (q.exec()) {
        while (q.next())
            pts << QPointF(q.value(1).toDouble(), q.value(0).toDouble());   // x = lon, y = lat
    }
    std::reverse(pts.begin(), pts.end());   // urut dari titik terlama ke terbaru
    m_map->setTrack(pts);
}

// ------------------------------------------------------------------- aksi ---

void GpsWidget::onSelectionChanged()
{
    const int row = m_table->currentRow();
    if (row < 0 || !m_table->item(row, 0)) return;

    m_selectedId = m_table->item(row, 0)->text().toInt();
    updateMarkers();
    updateDetail();
    loadTrack();

    if (const Row *r = selectedRow(); r && r->hasLoc)
        m_map->centerOn(r->lat, r->lon, 15);
}

bool GpsWidget::kirimLokasi(int motorId, double lat, double lon, double kec, QString *error)
{
    QSqlQuery q(Database::instance().db());
    q.prepare("EXEC dbo.sp_UpdateLokasiGPS ?, ?, ?, ?");
    q.addBindValue(motorId);
    q.addBindValue(lat);
    q.addBindValue(lon);
    q.addBindValue(kec);
    if (!q.exec()) {
        if (error) *error = q.lastError().text();
        return false;
    }
    return true;
}

void GpsWidget::onPerbaruiLokasi()
{
    if (m_rows.isEmpty()) {
        QMessageBox::information(this, "Info", "Belum ada data motor.");
        return;
    }

    QDialog dlg(this);
    dlg.setWindowTitle("Perbarui Lokasi GPS");
    dlg.setMinimumWidth(420);

    auto *layout = new QVBoxLayout(&dlg);
    auto *form = new QFormLayout;

    auto *cmb = new QComboBox;
    for (const Row& r : std::as_const(m_rows))
        cmb->addItem(QString("%1 - %2").arg(r.nama, r.plat), r.id);

    auto *lat = new QDoubleSpinBox;
    lat->setDecimals(6);
    lat->setRange(-90, 90);
    auto *lon = new QDoubleSpinBox;
    lon->setDecimals(6);
    lon->setRange(-180, 180);
    auto *kec = new QDoubleSpinBox;
    kec->setDecimals(0);
    kec->setRange(0, 250);
    kec->setSuffix(" km/jam");

    // Isi form dengan posisi terakhir motor yang dipilih
    auto fill = [&]() {
        const int id = cmb->currentData().toInt();
        for (const Row& r : std::as_const(m_rows)) {
            if (r.id != id) continue;
            lat->setValue(r.hasLoc ? r.lat : -6.2088);
            lon->setValue(r.hasLoc ? r.lon : 106.8456);
            kec->setValue(r.hasLoc ? r.kec : 0);
            break;
        }
    };
    connect(cmb, QOverload<int>::of(&QComboBox::currentIndexChanged), &dlg, fill);

    int idx = cmb->findData(m_selectedId);
    if (idx >= 0) cmb->setCurrentIndex(idx);
    fill();

    form->addRow("Motor:", cmb);
    form->addRow("Latitude:", lat);
    form->addRow("Longitude:", lon);
    form->addRow("Kecepatan:", kec);
    layout->addLayout(form);

    auto *hint = new QLabel("Tips: klik kanan titik di Google Maps untuk menyalin koordinatnya.");
    hint->setStyleSheet("color: #64748b; font-size: 11px;");
    layout->addWidget(hint);

    auto *btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    layout->addWidget(btns);
    connect(btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);

    if (dlg.exec() != QDialog::Accepted) return;

    const int motorId = cmb->currentData().toInt();
    QString err;
    if (!kirimLokasi(motorId, lat->value(), lon->value(), kec->value(), &err)) {
        QMessageBox::critical(this, "Error", "Gagal menyimpan lokasi:\n" + err);
        return;
    }

    m_selectedId = motorId;
    refresh();
    m_map->centerOn(lat->value(), lon->value(), 15);
}

void GpsWidget::onToggleSimulasi(bool on)
{
    if (on) {
        int disewa = 0;
        for (const Row& r : std::as_const(m_rows))
            if (r.hasLoc && r.status == "Disewa") ++disewa;

        m_btnSim->setText("⏹  Hentikan Simulasi");
        if (disewa == 0) {
            m_lblInfo->setText("🛰 Mode simulasi aktif — belum ada motor yang disewa, jadi semua motor "
                               "digerakkan acak setiap 3 detik (data uji coba).");
        } else {
            m_lblInfo->setText(QString("🛰 Mode simulasi aktif — %1 motor yang sedang disewa digerakkan "
                                       "acak setiap 3 detik (data uji coba).").arg(disewa));
        }
        m_lblInfo->show();
        m_timerSim->start();
    } else {
        m_btnSim->setText("🛰  Mulai Simulasi");
        m_lblInfo->hide();
        m_timerSim->stop();
    }
}

void GpsWidget::stepSimulasi()
{
    auto *rng = QRandomGenerator::global();
    bool changed = false;

    // Gerakkan motor yang sedang disewa; bila tidak ada satupun, gerakkan semua motor
    bool adaDisewa = false;
    for (const Row& r : std::as_const(m_rows))
        if (r.hasLoc && r.status == "Disewa") { adaDisewa = true; break; }

    for (const Row& r : std::as_const(m_rows)) {
        if (!r.hasLoc) continue;
        if (adaDisewa && r.status != "Disewa") continue;

        double h = m_heading.value(r.id, rng->generateDouble() * 6.283185307179586);
        h += (rng->generateDouble() - 0.5) * 0.8;          // belok sedikit
        m_heading[r.id] = h;

        const double step = 0.0005 + rng->generateDouble() * 0.0006;   // ± 55–120 m
        const double lat = qBound(-85.0, r.lat + step * std::cos(h), 85.0);
        const double lon = qBound(-180.0, r.lon + step * std::sin(h), 180.0);
        const double kec = 15.0 + rng->generateDouble() * 35.0;

        if (kirimLokasi(r.id, lat, lon, kec))
            changed = true;
    }

    if (changed) refresh();
}

void GpsWidget::onGoogleMaps()
{
    const Row *r = selectedRow();
    if (!r || !r->hasLoc) {
        QMessageBox::information(this, "Info", "Pilih motor yang sudah memiliki data lokasi.");
        return;
    }
    QDesktopServices::openUrl(QUrl(QString("https://www.google.com/maps?q=%1,%2")
                                       .arg(r->lat, 0, 'f', 6).arg(r->lon, 0, 'f', 6)));
}
