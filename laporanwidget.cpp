#include "laporanwidget.h"
#include "database.h"
#include "pagestyle.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QComboBox>
#include <QTableWidget>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QFrame>
#include <QSqlQuery>
#include <QSqlError>
#include <QLocale>
#include <QDate>
#include <QFileDialog>
#include <QMessageBox>
#include <QPrinter>
#include <QPrintDialog>
#include <QTextDocument>
#include <QPageSize>

LaporanWidget::LaporanWidget(QWidget *parent) : QWidget(parent)
{
    setupUi();
    refresh();
}

void LaporanWidget::setupUi()
{
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(30, 25, 30, 25);
    mainLayout->setSpacing(16);

    // ===== HEADER =====
    mainLayout->addWidget(PageStyle::banner("📈", "Laporan Bulanan",
        "Rekap transaksi, pendapatan, dan denda per bulan.", "#8b5cf6", "#d946ef", true));

    auto *headerLayout = new QHBoxLayout;
    headerLayout->addStretch();

    // Filter Bulan & Tahun
    m_cmbBulan = new QComboBox;
    m_cmbBulan->setMinimumHeight(36);
    m_cmbBulan->setStyleSheet("QComboBox { background: white; border: 1px solid #cbd5e1; border-radius: 8px; padding: 0 12px; }");
    QStringList bulan = {"Januari", "Februari", "Maret", "April", "Mei", "Juni",
                         "Juli", "Agustus", "September", "Oktober", "November", "Desember"};
    m_cmbBulan->addItems(bulan);
    m_cmbBulan->setCurrentIndex(QDate::currentDate().month() - 1);

    m_cmbTahun = new QComboBox;
    m_cmbTahun->setMinimumHeight(36);
    m_cmbTahun->setStyleSheet("QComboBox { background: white; border: 1px solid #cbd5e1; border-radius: 8px; padding: 0 12px; }");
    int currentYear = QDate::currentDate().year();
    for (int i = currentYear - 2; i <= currentYear + 1; ++i) {
        m_cmbTahun->addItem(QString::number(i));
    }
    m_cmbTahun->setCurrentText(QString::number(currentYear));

    auto *btnCetak = new QPushButton("🖨  Cetak PDF");
    btnCetak->setMinimumHeight(36);
    btnCetak->setCursor(Qt::PointingHandCursor);
    btnCetak->setStyleSheet("QPushButton { background: #2563eb; color: white; border: none; "
                            "border-radius: 8px; padding: 0 18px; font-weight: 600; }"
                            "QPushButton:hover { background: #1d4ed8; }");

    headerLayout->addWidget(new QLabel("Bulan:"));
    headerLayout->addWidget(m_cmbBulan);
    headerLayout->addWidget(new QLabel("Tahun:"));
    headerLayout->addWidget(m_cmbTahun);
    headerLayout->addSpacing(10);
    headerLayout->addWidget(btnCetak);

    mainLayout->addLayout(headerLayout);

    // ===== RINGKASAN KARTU =====
    auto *summaryLayout = new QHBoxLayout;
    summaryLayout->setSpacing(16);

    auto createCard = [](const QString& title, const QString& color, const QString& tint,
                         const QString& icon, QLabel*& valueLabel) {
        auto *card = new QFrame;
        card->setObjectName("sumCard");
        card->setStyleSheet(QString("#sumCard { background: qlineargradient(x1:0,y1:0,x2:1,y2:1, "
                                    "stop:0 white, stop:1 %2); border-radius: 14px; "
                                    "border: 1px solid #e2e8f0; border-left: 6px solid %1; }").arg(color, tint));
        card->setMinimumHeight(90);
        auto *l = new QHBoxLayout(card);
        l->setContentsMargins(20, 14, 20, 14);

        auto *col = new QVBoxLayout;
        auto *lblTitle = new QLabel(title);
        lblTitle->setStyleSheet(QString("color: %1; font-size: 13px; font-weight: 700; "
                                        "background: transparent; border: none;").arg(color));
        valueLabel = new QLabel("0");
        valueLabel->setStyleSheet("color: #0f172a; font-size: 24px; font-weight: 800; "
                                  "background: transparent; border: none;");
        col->addWidget(lblTitle);
        col->addWidget(valueLabel);

        auto *lblIcon = new QLabel(icon);
        lblIcon->setFixedSize(48, 48);
        lblIcon->setAlignment(Qt::AlignCenter);
        lblIcon->setStyleSheet(QString("font-size: 22px; background: %1; border-radius: 24px; "
                                       "border: none;").arg(tint));
        l->addLayout(col, 1);
        l->addWidget(lblIcon);
        return card;
    };

    summaryLayout->addWidget(createCard("Total Transaksi", "#2563eb", "#dbeafe", "📄", m_lblTotalTransaksi));
    summaryLayout->addWidget(createCard("Total Pendapatan", "#16a34a", "#dcfce7", "💰", m_lblTotalPendapatan));
    summaryLayout->addWidget(createCard("Total Denda", "#dc2626", "#fee2e2", "⚠️", m_lblTotalDenda));

    mainLayout->addLayout(summaryLayout);

    // ===== TABEL =====
    m_table = new QTableWidget;
    m_table->setColumnCount(7);
    m_table->setHorizontalHeaderLabels({"Tgl Sewa", "No. Transaksi", "Penyewa", "Motor", "Total Biaya", "Denda", "Status"});
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_table->verticalHeader()->setVisible(false);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(true);
    m_table->setStyleSheet(PageStyle::tableStyle("#f3e8ff", "#6b21a8", "#fdf4ff", "#e9d5ff"));
    m_table->setMinimumHeight(360);   // tabel tidak terjepit; jika jendela pendek, halaman bisa di-scroll
    m_table->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    mainLayout->addWidget(m_table, 1);

    // Signals
    connect(m_cmbBulan, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &LaporanWidget::onFilterChanged);
    connect(m_cmbTahun, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &LaporanWidget::onFilterChanged);
    connect(btnCetak, &QPushButton::clicked, this, &LaporanWidget::onCetakPDF);
}

void LaporanWidget::refresh()
{
    loadData();
}

void LaporanWidget::onFilterChanged()
{
    loadData();
}

void LaporanWidget::loadData()
{
    int bulan = m_cmbBulan->currentIndex() + 1;
    int tahun = m_cmbTahun->currentText().toInt();

    QSqlQuery q(Database::instance().db());
    q.prepare(R"(
        SELECT p.tgl_sewa, p.no_transaksi, p.penyewa, m.nama + ' - ' + m.plat,
               p.biaya_sewa, p.denda, p.status
        FROM penyewaan p
        JOIN motor m ON m.id = p.motor_id
        WHERE YEAR(p.tgl_sewa) = ? AND MONTH(p.tgl_sewa) = ?
        ORDER BY p.tgl_sewa DESC
    )");
    q.addBindValue(tahun);
    q.addBindValue(bulan);
    q.exec();

    m_table->setRowCount(0);
    int row = 0;
    double totalPendapatan = 0;
    double totalDenda = 0;
    int totalTransaksi = 0;
    QLocale loc(QLocale::Indonesian);

    while (q.next()) {
        m_table->insertRow(row);

        QDateTime tgl = q.value(0).toDateTime();
        m_table->setItem(row, 0, new QTableWidgetItem(tgl.toString("dd/MM/yyyy")));
        m_table->setItem(row, 1, new QTableWidgetItem(q.value(1).toString()));
        m_table->setItem(row, 2, new QTableWidgetItem(q.value(2).toString()));
        m_table->setItem(row, 3, new QTableWidgetItem(q.value(3).toString()));

        double biaya = q.value(4).toDouble();
        double denda = q.value(5).toDouble();

        m_table->setItem(row, 4, new QTableWidgetItem("Rp " + loc.toString(biaya, 'f', 0)));

        auto *itemDenda = new QTableWidgetItem("Rp " + loc.toString(denda, 'f', 0));
        if (denda > 0) itemDenda->setForeground(QColor("#dc2626"));
        m_table->setItem(row, 5, itemDenda);

        auto *itemStatus = new QTableWidgetItem(q.value(6).toString());
        itemStatus->setForeground(q.value(6).toString() == "Aktif" ? QColor("#f59e0b") : QColor("#16a34a"));
        m_table->setItem(row, 6, itemStatus);

        totalPendapatan += biaya;
        totalDenda += denda;
        totalTransaksi++;
        row++;
    }

    m_lblTotalTransaksi->setText(QString::number(totalTransaksi));
    m_lblTotalPendapatan->setText("Rp " + loc.toString(totalPendapatan, 'f', 0));
    m_lblTotalDenda->setText("Rp " + loc.toString(totalDenda, 'f', 0));
}

void LaporanWidget::onCetakPDF()
{
    if (m_table->rowCount() == 0) {
        QMessageBox::information(this, "Info", "Tidak ada data untuk dicetak pada bulan ini.");
        return;
    }

    QString fileName = QFileDialog::getSaveFileName(this, "Simpan Laporan PDF",
                                                    QString("Laporan_Rental_%1_%2.pdf").arg(m_cmbBulan->currentText(), m_cmbTahun->currentText()),
                                                    "PDF Files (*.pdf)");

    if (fileName.isEmpty()) return;

    QPrinter printer(QPrinter::HighResolution);
    printer.setOutputFormat(QPrinter::PdfFormat);
    printer.setOutputFileName(fileName);
    printer.setPageSize(QPageSize(QPageSize::A4));
    printer.setPageOrientation(QPageLayout::Landscape);

    // Buat HTML untuk PDF
    QString html = QString(R"(
        <div style='font-family: "Segoe UI", Arial; color: #0f172a;'>
            <h1 style='text-align: center; color: #2563eb; margin-bottom: 5px;'>LAPORAN BULANAN RENTAL MOTOR</h1>
            <p style='text-align: center; color: #64748b; margin-top: 0;'>
                Periode: %1 %2
            </p>
            <hr style='border: 1px solid #e2e8f0;'>

            <table width='100%' style='margin-bottom: 15px; font-size: 14px;'>
                <tr>
                    <td><b>Total Transaksi:</b> %3</td>
                    <td><b>Total Pendapatan:</b> Rp %4</td>
                    <td><b>Total Denda:</b> Rp %5</td>
                </tr>
            </table>

            <table width='100%' style='border-collapse: collapse; font-size: 12px;'>
                <thead>
                    <tr style='background: #f1f5f9;'>
                        <th style='border: 1px solid #cbd5e1; padding: 8px;'>Tgl Sewa</th>
                        <th style='border: 1px solid #cbd5e1; padding: 8px;'>No. Transaksi</th>
                        <th style='border: 1px solid #cbd5e1; padding: 8px;'>Penyewa</th>
                        <th style='border: 1px solid #cbd5e1; padding: 8px;'>Motor</th>
                        <th style='border: 1px solid #cbd5e1; padding: 8px;'>Biaya Sewa</th>
                        <th style='border: 1px solid #cbd5e1; padding: 8px;'>Denda</th>
                        <th style='border: 1px solid #cbd5e1; padding: 8px;'>Status</th>
                    </tr>
                </thead>
                <tbody>
    )").arg(m_cmbBulan->currentText(), m_cmbTahun->currentText(),
                            m_lblTotalTransaksi->text(),
                            m_lblTotalPendapatan->text().replace("Rp ", ""),
                            m_lblTotalDenda->text().replace("Rp ", ""));

    for (int i = 0; i < m_table->rowCount(); ++i) {
        html += "<tr>";
        for (int j = 0; j < m_table->columnCount(); ++j) {
            QString text = m_table->item(i, j) ? m_table->item(i, j)->text() : "";
            html += QString("<td style='border: 1px solid #cbd5e1; padding: 6px;'>%1</td>").arg(text);
        }
        html += "</tr>";
    }

    html += R"(
                </tbody>
            </table>
            <p style='text-align: right; margin-top: 30px; font-size: 11px; color: #94a3b8;'>
                Dicetak otomatis oleh Sistem Rental Motor<br>
                Tanggal Cetak: )" + QDateTime::currentDateTime().toString("dd/MM/yyyy HH:mm") + R"(
            </p>
        </div>
    )";

    QTextDocument doc;
    doc.setHtml(html);
    doc.setPageSize(printer.pageRect(QPrinter::Point).size());
    doc.print(&printer);

    QMessageBox::information(this, "Sukses", "Laporan berhasil disimpan sebagai PDF:\n" + fileName);
}