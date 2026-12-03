#include "notadialog.h"
#include "database.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QTextBrowser>
#include <QSqlQuery>
#include <QDateTime>
#include <QLocale>
#include <QPrinter>
#include <QPrintDialog>
#include <QTextDocument>
#include <QFileDialog>
#include <QMessageBox>
#include <QPageSize>
#include <QPainter>

NotaDialog::NotaDialog(int penyewaanId, QWidget *parent)
    : QDialog(parent), m_id(penyewaanId)
{
    setWindowTitle("Nota Transaksi");
    resize(560, 760);
    setStyleSheet("QDialog { background: #f8fafc; }");

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(20, 20, 20, 20);
    layout->setSpacing(12);

    auto *title = new QLabel("🧾 Nota Pembayaran");
    title->setStyleSheet("font-size: 20px; font-weight: bold; color: #0f172a;");
    layout->addWidget(title);

    auto *browser = new QTextBrowser;
    browser->setHtml(buildNotaHtml(m_id));
    browser->setStyleSheet("QTextBrowser { background: white; border: 1px solid #e2e8f0; "
                           "border-radius: 10px; padding: 15px; font-size: 13px; }");
    layout->addWidget(browser, 1);

    auto *btns = new QHBoxLayout;
    auto *btnCetak = new QPushButton("🖨  Cetak / PDF");
    btnCetak->setMinimumHeight(40);
    btnCetak->setCursor(Qt::PointingHandCursor);
    btnCetak->setStyleSheet("QPushButton { background: #2563eb; color: white; border: none; "
                            "border-radius: 8px; padding: 0 20px; font-weight: 600; }"
                            "QPushButton:hover { background: #1d4ed8; }");

    auto *btnTutup = new QPushButton("Tutup");
    btnTutup->setMinimumHeight(40);
    btnTutup->setCursor(Qt::PointingHandCursor);
    btnTutup->setStyleSheet("QPushButton { background: #e2e8f0; color: #334155; border: none; "
                            "border-radius: 8px; padding: 0 20px; font-weight: 600; }"
                            "QPushButton:hover { background: #cbd5e1; }");

    btns->addWidget(btnTutup);
    btns->addWidget(btnCetak, 1);
    layout->addLayout(btns);

    connect(btnTutup, &QPushButton::clicked, this, &QDialog::accept);
    connect(btnCetak, &QPushButton::clicked, this, &NotaDialog::onCetak);
}

QString NotaDialog::buildNotaHtml(int id)
{
    QSqlQuery q(Database::instance().db());
    q.prepare(R"(
        SELECT p.no_transaksi, p.penyewa, p.no_hp, p.alamat,
               m.nama, m.plat, p.tgl_sewa, p.tgl_kembali_rencana,
               p.tgl_kembali_aktual, p.durasi, p.satuan,
               p.biaya_sewa, p.denda, p.total, p.pembayaran, p.status,
               p.nik, p.no_sim, p.jaminan
        FROM penyewaan p JOIN motor m ON m.id=p.motor_id
        WHERE p.id=?
    )");
    q.addBindValue(id);
    if (!q.exec() || !q.next()) return "<p>Data tidak ditemukan.</p>";

    QString noTrx = q.value(0).toString();
    QString penyewa = q.value(1).toString();
    QString hp = q.value(2).toString();
    QString alamat = q.value(3).toString();
    QString motor = q.value(4).toString() + " - " + q.value(5).toString();
    QDateTime tglSewa = q.value(6).toDateTime();
    QDateTime tglKembali = q.value(7).toDateTime();
    QDateTime tglAktual = q.value(8).toDateTime();
    int durasi = q.value(9).toInt();
    QString satuan = q.value(10).toString();
    double biaya = q.value(11).toDouble();
    double denda = q.value(12).toDouble();
    double total = q.value(13).toDouble();
    double bayar = q.value(14).toDouble();
    QString status = q.value(15).toString();

    QString nik = q.value(16).toString();
    QString noSim = q.value(17).toString();
    QString jaminan = q.value(18).toString();

    QLocale loc(QLocale::Indonesian);
    auto rp = [&](double v){ return "Rp " + loc.toString(v, 'f', 0); };

    QString warnaStatus = (status == "Selesai") ? "#16a34a" : "#dc2626";

    QString infoAktual = tglAktual.isValid()
                             ? tglAktual.toString("dd/MM/yyyy HH:mm")
                             : "<i style='color:#94a3b8;'>Belum dikembalikan</i>";

    QString dendaRow = "";
    if (denda > 0) {
        dendaRow = QString(
                       "<tr>"
                       "<td style='padding: 8px; color:#dc2626;'><b>Denda Keterlambatan</b></td>"
                       "<td style='padding: 8px; text-align: right; color:#dc2626; font-weight: bold;'>%1</td>"
                       "</tr>"
                       ).arg(rp(denda));
    }

    double kembalian = bayar - total;
    QString kembalianRow = "";
    if (kembalian >= 0) {
        kembalianRow = QString(
                           "<tr>"
                           "<td style='padding: 8px; color:#16a34a;'><b>Kembalian</b></td>"
                           "<td style='padding: 8px; text-align: right; color:#16a34a; font-weight: bold;'>%1</td>"
                           "</tr>"
                           ).arg(rp(kembalian));
    }

    // Menggunakan string murni dan fungsi replace agar 100% aman dari crash
    QString html = R"(
        <div style='font-family: "Segoe UI", Arial, sans-serif; color: #0f172a;'>
            <div style='text-align:center; padding-bottom: 12px; border-bottom: 2px solid #2563eb;'>
                <div style='font-size: 20px; font-weight: bold; color: #2563eb;'>RENTAL MOTOR KITO</div>
                <div style='font-size: 11px; color: #2563eb; font-style: italic;'>Sewa Mudah, Perjalanan Lancar</div>
                <div style='font-size: 11px; color: #64748b;'>Jl. Raya Motor No. 88 • Telp: 021-1234567</div>
                <div style='font-size: 11px; color: #64748b;'>Email: info@rentalmotor.id</div>
            </div>

            <table style='width:100%; margin-top: 15px; font-size: 12px;'>
                <tr>
                    <td style='padding: 3px 0;'><b>No. Transaksi</b></td>
                    <td style='padding: 3px 0; text-align: right;'>{{NO_TRX}}</td>
                </tr>
                <tr>
                    <td style='padding: 3px 0;'><b>Tanggal Cetak</b></td>
                    <td style='padding: 3px 0; text-align: right;'>{{TGL_CETAK}}</td>
                </tr>
                <tr>
                    <td style='padding: 3px 0;'><b>Status</b></td>
                    <td style='padding: 3px 0; text-align: right;'>
                        <span style='color: {{WARNA_STATUS}}; font-weight: bold;'>● {{STATUS}}</span>
                    </td>
                </tr>
            </table>

            <div style='margin-top: 18px; padding: 12px; background: #f1f5f9; border-radius: 6px;'>
                <div style='font-size: 10px; color: #64748b; text-transform: uppercase; letter-spacing: 1px;'>Data Penyewa (Terverifikasi)</div>
                <div style='margin-top: 6px; font-size: 13px; line-height: 1.6;'>
                    <b>{{PENYEWA}}</b><br>
                    HP: {{HP}}<br>
                    Alamat: {{ALAMAT}}<br>
                    <span style='color: #16a34a; font-weight: bold;'>
                        NIK: {{NIK}} | SIM: {{SIM}}<br>
                        Jaminan: {{JAMINAN}}
                    </span>
                </div>
            </div>

            <div style='margin-top: 10px; padding: 12px; background: #dbeafe; border-radius: 6px;'>
                <div style='font-size: 10px; color: #1e40af; text-transform: uppercase; letter-spacing: 1px;'>Data Motor</div>
                <div style='margin-top: 6px; font-size: 14px; font-weight: bold;'>{{MOTOR}}</div>
            </div>

            <table style='width:100%; margin-top: 15px; font-size: 12px; border-collapse: collapse;'>
                <tr style='background: #f8fafc;'>
                    <td style='padding: 8px; border-bottom: 1px solid #e2e8f0;'><b>Tanggal Sewa</b></td>
                    <td style='padding: 8px; border-bottom: 1px solid #e2e8f0; text-align: right;'>{{TGL_SEWA}}</td>
                </tr>
                <tr>
                    <td style='padding: 8px; border-bottom: 1px solid #e2e8f0;'><b>Tgl Kembali Rencana</b></td>
                    <td style='padding: 8px; border-bottom: 1px solid #e2e8f0; text-align: right;'>{{TGL_KEMBALI}}</td>
                </tr>
                <tr style='background: #f8fafc;'>
                    <td style='padding: 8px; border-bottom: 1px solid #e2e8f0;'><b>Tgl Kembali Aktual</b></td>
                    <td style='padding: 8px; border-bottom: 1px solid #e2e8f0; text-align: right;'>{{TGL_AKTUAL}}</td>
                </tr>
                <tr>
                    <td style='padding: 8px; border-bottom: 1px solid #e2e8f0;'><b>Durasi Sewa</b></td>
                    <td style='padding: 8px; border-bottom: 1px solid #e2e8f0; text-align: right;'>{{DURASI}} {{SATUAN}}</td>
                </tr>
            </table>

            <div style='margin-top: 18px; border-top: 2px dashed #cbd5e1; padding-top: 12px;'>
                <div style='font-size: 10px; color: #64748b; text-transform: uppercase; letter-spacing: 1px; margin-bottom: 6px;'>Rincian Biaya</div>
                <table style='width:100%; font-size: 12px; border-collapse: collapse;'>
                    <tr>
                        <td style='padding: 8px;'><b>Biaya Sewa</b></td>
                        <td style='padding: 8px; text-align: right;'>{{BIAYA}}</td>
                    </tr>
                    {{DENDA_ROW}}
                    <tr style='background: #eff6ff; border-top: 1px solid #bfdbfe;'>
                        <td style='padding: 10px; font-size: 14px;'><b>TOTAL</b></td>
                        <td style='padding: 10px; text-align: right; font-size: 15px; font-weight: bold; color: #1d4ed8;'>{{TOTAL}}</td>
                    </tr>
                    <tr>
                        <td style='padding: 8px;'><b>Pembayaran</b></td>
                        <td style='padding: 8px; text-align: right;'>{{BAYAR}}</td>
                    </tr>
                    {{KEMBALIAN_ROW}}
                </table>
            </div>

            <div style='margin-top: 22px; text-align: center; font-size: 10px; color: #94a3b8;
                        border-top: 1px dashed #e2e8f0; padding-top: 12px;'>
                Terima kasih telah menggunakan layanan kami 🙏<br>
                Nota ini dibuat secara otomatis oleh sistem.
            </div>
        </div>
    )";

    // Proses Replace Data
    html.replace("{{NO_TRX}}", noTrx);
    html.replace("{{TGL_CETAK}}", QDateTime::currentDateTime().toString("dd/MM/yyyy HH:mm"));
    html.replace("{{WARNA_STATUS}}", warnaStatus);
    html.replace("{{STATUS}}", status);
    html.replace("{{PENYEWA}}", penyewa);
    html.replace("{{HP}}", hp);
    html.replace("{{ALAMAT}}", alamat.isEmpty() ? "-" : alamat);
    html.replace("{{NIK}}", nik);
    html.replace("{{SIM}}", noSim);
    html.replace("{{JAMINAN}}", jaminan);
    html.replace("{{MOTOR}}", motor);
    html.replace("{{TGL_SEWA}}", tglSewa.toString("dd/MM/yyyy HH:mm"));
    html.replace("{{TGL_KEMBALI}}", tglKembali.toString("dd/MM/yyyy HH:mm"));
    html.replace("{{TGL_AKTUAL}}", infoAktual);
    html.replace("{{DURASI}}", QString::number(durasi));
    html.replace("{{SATUAN}}", satuan);
    html.replace("{{BIAYA}}", rp(biaya));
    html.replace("{{DENDA_ROW}}", dendaRow);
    html.replace("{{TOTAL}}", rp(total));
    html.replace("{{BAYAR}}", rp(bayar));
    html.replace("{{KEMBALIAN_ROW}}", kembalianRow);

    return html;
}

void NotaDialog::onCetak()
{
    QPrinter printer(QPrinter::HighResolution);
    printer.setPageSize(QPageSize(QPageSize::A5));
    printer.setPageOrientation(QPageLayout::Portrait);

    QPrintDialog dialog(&printer, this);
    dialog.setWindowTitle("Cetak Nota");

    if (dialog.exec() != QDialog::Accepted)
        return;

    QTextDocument doc;
    doc.setHtml(buildNotaHtml(m_id));
    doc.setPageSize(printer.pageRect(QPrinter::Point).size());
    doc.print(&printer);

    QMessageBox::information(this, "Sukses",
                             "Nota berhasil dikirim ke printer.");
}