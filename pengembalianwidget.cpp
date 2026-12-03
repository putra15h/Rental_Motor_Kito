#include "pengembalianwidget.h"
#include "database.h"
#include "notadialog.h"
#include "pagestyle.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTableWidget>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QLineEdit>
#include <QMessageBox>
#include <QSqlQuery>
#include <QSqlError>
#include <QDateTime>
#include <QLocale>
#include <QInputDialog>

PengembalianWidget::PengembalianWidget(QWidget *parent) : QWidget(parent)
{
    setupUi();
    refresh();
}

void PengembalianWidget::setupUi()
{
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(30, 25, 30, 25);
    mainLayout->setSpacing(16);

    mainLayout->addWidget(PageStyle::banner("↩️", "Pengembalian Motor",
        "Kelola pengembalian motor dan hitung denda keterlambatan.", "#f97316", "#ec4899", true));

    auto *toolbar = new QHBoxLayout;
    m_search = new QLineEdit;
    m_search->setPlaceholderText("🔍  Cari transaksi aktif...");
    m_search->setMinimumHeight(40);
    m_search->setStyleSheet("QLineEdit { background: white; border: 1px solid #cbd5e1; "
                            "border-radius: 8px; padding: 0 12px; font-size: 13px; }");

    auto *btnKembali = new QPushButton("↩  Proses Pengembalian");
    btnKembali->setMinimumHeight(40);
    btnKembali->setCursor(Qt::PointingHandCursor);
    btnKembali->setStyleSheet("QPushButton { background: #16a34a; color: white; "
                              "border: none; border-radius: 8px; padding: 0 18px; "
                              "font-weight: 600; } QPushButton:hover { background: #15803d; }");

    auto *btnNota = new QPushButton("📄  Lihat Nota");
    btnNota->setMinimumHeight(40);
    btnNota->setCursor(Qt::PointingHandCursor);
    btnNota->setStyleSheet("QPushButton { background: #2563eb; color: white; "
                           "border: none; border-radius: 8px; padding: 0 18px; "
                           "font-weight: 600; } QPushButton:hover { background: #1d4ed8; }");

    toolbar->addWidget(m_search, 1);
    toolbar->addWidget(btnNota);
    toolbar->addWidget(btnKembali);
    mainLayout->addLayout(toolbar);

    m_table = new QTableWidget;
    m_table->setColumnCount(8);
    m_table->setHorizontalHeaderLabels({
        "ID", "No. Transaksi", "Penyewa", "Motor",
        "Tgl Sewa", "Rencana Kembali", "Total", "Status"
    });
    auto *hh = m_table->horizontalHeader();
    hh->setSectionResizeMode(QHeaderView::ResizeToContents);   // tanggal & total tidak terpotong "..."
    hh->setSectionResizeMode(2, QHeaderView::Stretch);          // Penyewa
    hh->setSectionResizeMode(3, QHeaderView::Stretch);          // Motor
    hh->setMinimumSectionSize(70);
    m_table->verticalHeader()->setVisible(false);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(true);
    m_table->setStyleSheet(PageStyle::tableStyle("#ffedd5", "#9a3412", "#fff7ed", "#fed7aa"));
    m_table->setMinimumHeight(360);   // tabel tidak terjepit; jika jendela pendek, halaman bisa di-scroll
    m_table->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    mainLayout->addWidget(m_table, 1);

    connect(btnKembali, &QPushButton::clicked, this, &PengembalianWidget::onKembalikan);
    connect(btnNota, &QPushButton::clicked, this, &PengembalianWidget::onLihatNota);
    connect(m_search, &QLineEdit::textChanged, this, [this]{ loadData(); });
}

void PengembalianWidget::refresh()
{
    loadData();
}

void PengembalianWidget::loadData()
{
    QString filter = m_search->text().trimmed();
    QSqlQuery q(Database::instance().db());
    QString sql = R"(
        SELECT p.id, p.no_transaksi, p.penyewa, m.nama + ' - ' + m.plat,
               p.tgl_sewa, p.tgl_kembali_rencana, p.total, p.status
        FROM penyewaan p
        JOIN motor m ON m.id = p.motor_id
        WHERE 1=1
    )";
    if (!filter.isEmpty()) {
        sql += " AND (p.penyewa LIKE ? OR p.no_transaksi LIKE ? OR m.nama LIKE ?)";
    }
    sql += " ORDER BY CASE WHEN p.status='Aktif' THEN 0 ELSE 1 END, p.id DESC";

    q.prepare(sql);
    if (!filter.isEmpty()) {
        q.addBindValue("%" + filter + "%");
        q.addBindValue("%" + filter + "%");
        q.addBindValue("%" + filter + "%");
    }
    q.exec();

    m_table->setRowCount(0);
    int row = 0;
    while (q.next()) {
        m_table->insertRow(row);
        m_table->setItem(row, 0, new QTableWidgetItem(q.value(0).toString()));
        m_table->setItem(row, 1, new QTableWidgetItem(q.value(1).toString()));
        m_table->setItem(row, 2, new QTableWidgetItem(q.value(2).toString()));
        m_table->setItem(row, 3, new QTableWidgetItem(q.value(3).toString()));

        QDateTime tglSewa = q.value(4).toDateTime();
        QDateTime tglKembali = q.value(5).toDateTime();

        m_table->setItem(row, 4, new QTableWidgetItem(tglSewa.toString("dd/MM/yyyy HH:mm")));
        m_table->setItem(row, 5, new QTableWidgetItem(tglKembali.toString("dd/MM/yyyy HH:mm")));

        double total = q.value(6).toDouble();
        m_table->setItem(row, 6, new QTableWidgetItem("Rp " +
                                                      QLocale(QLocale::Indonesian).toString(total, 'f', 0)));

        auto *itemStatus = new QTableWidgetItem(q.value(7).toString());
        itemStatus->setForeground(q.value(7).toString() == "Aktif"
                                      ? QColor("#dc2626") : QColor("#16a34a"));
        m_table->setItem(row, 7, itemStatus);
        row++;
    }
}

void PengembalianWidget::onKembalikan()
{
    int row = m_table->currentRow();
    if (row < 0) {
        QMessageBox::warning(this, "Peringatan", "Pilih transaksi yang ingin diproses.");
        return;
    }

    QString status = m_table->item(row, 7)->text();
    if (status == "Selesai") {
        QMessageBox::information(this, "Info", "Transaksi ini sudah selesai.");
        return;
    }

    int id = m_table->item(row, 0)->text().toInt();

    QSqlQuery get(Database::instance().db());
    get.prepare("SELECT motor_id, tgl_kembali_rencana, biaya_sewa, satuan, durasi "
                "FROM penyewaan WHERE id=?");
    get.addBindValue(id);
    if (!get.exec() || !get.next()) return;

    int motorId = get.value(0).toInt();
    QDateTime tglRencana = get.value(1).toDateTime();
    double biayaSewa = get.value(2).toDouble();
    QString satuan = get.value(3).toString();
    int durasi = get.value(4).toInt();

    QDateTime now = Database::clean(QDateTime::currentDateTime());
    qint64 detikTerlambat = tglRencana.secsTo(now);
    double denda = 0;

    if (detikTerlambat > 0) {
        double jamTerlambat = detikTerlambat / 3600.0;
        // Denda: 10% dari biaya sewa per jam keterlambatan
        double biayaPerJam = biayaSewa / qMax(1, durasi);
        denda = jamTerlambat * biayaPerJam * 0.5;
        denda = qMax(denda, biayaPerJam); // Minimal 1 jam
    }

    const bool terlambat = detikTerlambat > 0;
    const QString telat = terlambat ? QString("%1 jam").arg(detikTerlambat / 3600.0, 0, 'f', 1)
                                    : QString("Tidak ada");
    const QString dendaTxt = "Rp " + QLocale(QLocale::Indonesian).toString(denda, 'f', 0);
    const QString warna = terlambat ? "#dc2626" : "#16a34a";

    const QString info = QString(
        "<div style='font-size:15px; font-weight:700; color:#0f172a;'>Detail Pengembalian</div><br>"
        "<table cellspacing='0' cellpadding='5'>"
        "<tr><td style='color:#64748b;'>Rencana kembali</td><td><b>%1</b></td></tr>"
        "<tr><td style='color:#64748b;'>Waktu sekarang</td><td><b>%2</b></td></tr>"
        "<tr><td style='color:#64748b;'>Keterlambatan</td><td><b style='color:%5;'>%3</b></td></tr>"
        "<tr><td style='color:#64748b;'>Denda</td><td><b style='color:%5; font-size:15px;'>%4</b></td></tr>"
        "</table><br>"
        "<span style='color:#334155;'>Lanjutkan proses pengembalian?</span>"
        ).arg(tglRencana.toString("dd/MM/yyyy HH:mm"),
              now.toString("dd/MM/yyyy HH:mm"),
              telat, dendaTxt, warna);

    QMessageBox box(this);
    box.setIcon(QMessageBox::Question);
    box.setWindowTitle("Konfirmasi Pengembalian");
    box.setTextFormat(Qt::RichText);
    box.setText(info);
    box.setStandardButtons(QMessageBox::Yes | QMessageBox::No);
    box.setDefaultButton(QMessageBox::Yes);
    if (box.exec() != QMessageBox::Yes)
        return;

    // Update penyewaan
    QSqlQuery upd(Database::instance().db());
    upd.prepare("UPDATE penyewaan SET tgl_kembali_aktual=?, denda=?, total=total+?, "
                "status='Selesai' WHERE id=?");
    upd.addBindValue(now);
    upd.addBindValue(denda);
    upd.addBindValue(denda);
    upd.addBindValue(id);
    if (!upd.exec()) {
        QMessageBox::critical(this, "Error", upd.lastError().text());
        return;
    }

    // Update status motor
    QSqlQuery updMotor(Database::instance().db());
    updMotor.prepare("UPDATE motor SET status='Tersedia' WHERE id=?");
    updMotor.addBindValue(motorId);
    updMotor.exec();

    QMessageBox::information(this, "Sukses",
                             QString("Motor berhasil dikembalikan.\nDenda: Rp %1")
                                 .arg(QLocale(QLocale::Indonesian).toString(denda, 'f', 0)));

    NotaDialog dlg(id, this);
    dlg.exec();

    refresh();
}

void PengembalianWidget::onLihatNota()
{
    int row = m_table->currentRow();
    if (row < 0) {
        QMessageBox::warning(this, "Peringatan", "Pilih transaksi terlebih dahulu.");
        return;
    }
    int id = m_table->item(row, 0)->text().toInt();
    NotaDialog dlg(id, this);
    dlg.exec();
}