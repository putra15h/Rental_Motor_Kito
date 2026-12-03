#include "rentalwidget.h"
#include "database.h"
#include "notadialog.h"
#include "pagestyle.h"
#include "motorimage.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QComboBox>
#include <QLineEdit>
#include <QTextEdit>
#include <QDateTimeEdit>
#include <QSpinBox>
#include <QLabel>
#include <QPushButton>
#include <QMessageBox>
#include <QSqlQuery>
#include <QSqlError>
#include <QLocale>
#include <QDateTime>
#include <QFrame>
#include <QRegularExpression>

RentalWidget::RentalWidget(QWidget *parent) : QWidget(parent)
{
    setupUi();
    refresh();
}

void RentalWidget::setupUi()
{
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(30, 25, 30, 25);
    mainLayout->setSpacing(16);

    mainLayout->addWidget(PageStyle::banner("📝", "Form Penyewaan Motor",
        "Lengkapi data verifikasi diri dan pilih motor yang tersedia.", "#10b981", "#0891b2"));

    auto *hLayout = new QHBoxLayout;
    hLayout->setSpacing(18);

    // ===== LEFT: FORM =====
    auto *leftCard = new QFrame;
    leftCard->setObjectName("rentLeft");   // di-scope agar gaya tidak "bocor" ke label di dalamnya
    leftCard->setStyleSheet("#rentLeft { background: white; border-radius: 16px; border: 1px solid #e2e8f0; }");
    PageStyle::softShadow(leftCard);
    auto *leftLayout = new QVBoxLayout(leftCard);
    leftLayout->setContentsMargins(22, 22, 22, 22);
    leftLayout->setSpacing(12);

    auto *lblData = new QLabel("Data Penyewa & Verifikasi");
    lblData->setStyleSheet(PageStyle::sectionTitle("#10b981"));
    leftLayout->addWidget(lblData);

    auto *form = new QFormLayout;
    form->setSpacing(10);

    m_penyewa = new QLineEdit;
    m_penyewa->setPlaceholderText("Nama lengkap penyewa");

    m_noHp = new QLineEdit;
    m_noHp->setPlaceholderText("08xxxxxxxxxx");

    // --- TAMBAHAN VERIFIKASI ---
    m_nik = new QLineEdit;
    m_nik->setPlaceholderText("16 Digit NIK (KTP)");
    m_nik->setMaxLength(16);

    m_noSim = new QLineEdit;
    m_noSim->setPlaceholderText("Nomor SIM C");

    m_jaminan = new QComboBox;
    m_jaminan->addItems({"KTP Asli", "SIM C Asli", "Motor Lain", "Uang Tunai"});
    // ---------------------------

    m_alamat = new QTextEdit;
    m_alamat->setMaximumHeight(70);
    m_alamat->setPlaceholderText("Alamat lengkap");

    form->addRow("Nama Penyewa:", m_penyewa);
    form->addRow("No. HP:", m_noHp);
    form->addRow("NIK (KTP):", m_nik);
    form->addRow("No. SIM C:", m_noSim);
    form->addRow("Jaminan:", m_jaminan);
    form->addRow("Alamat:", m_alamat);
    leftLayout->addLayout(form);

    auto *lblMotor = new QLabel("Data Motor & Durasi");
    lblMotor->setStyleSheet(PageStyle::sectionTitle("#0891b2"));
    leftLayout->addWidget(lblMotor);

    auto *form2 = new QFormLayout;
    form2->setSpacing(10);

    m_cmbMotor = new QComboBox;
    m_cmbMotor->setMinimumHeight(34);

    m_lblInfoMotor = new QLabel("-");
    m_lblInfoMotor->setStyleSheet("color: #2563eb; font-weight: 600; font-size: 12px;");

    m_tglSewa = new QDateTimeEdit(QDateTime::currentDateTime());
    m_tglSewa->setDisplayFormat("dd/MM/yyyy HH:mm");
    m_tglSewa->setCalendarPopup(true);

    // Tanggal kembali dihitung otomatis dari tanggal sewa + durasi, jadi tidak diketik manual
    m_tglKembali = new QDateTimeEdit(QDateTime::currentDateTime().addDays(1));
    m_tglKembali->setDisplayFormat("dd/MM/yyyy HH:mm");
    m_tglKembali->setReadOnly(true);
    m_tglKembali->setButtonSymbols(QAbstractSpinBox::NoButtons);
    m_tglKembali->setToolTip("Otomatis: tanggal sewa + durasi");
    m_tglKembali->setStyleSheet("QDateTimeEdit { background: #f1f5f9; color: #0f172a; font-weight: 600; }");

    auto *durasiLayout = new QHBoxLayout;
    m_durasi = new QSpinBox;
    m_durasi->setRange(1, 9999);
    m_durasi->setValue(1);
    m_satuan = new QComboBox;
    m_satuan->addItems({"Jam", "Hari", "Minggu", "Tahun"});
    m_satuan->setCurrentIndex(1);
    durasiLayout->addWidget(m_durasi, 1);
    durasiLayout->addWidget(m_satuan, 1);

    form2->addRow("Pilih Motor:", m_cmbMotor);
    form2->addRow("", m_lblInfoMotor);

    m_imgMotor = new QLabel;
    m_imgMotor->setFixedSize(240, 140);
    m_imgMotor->setAlignment(Qt::AlignCenter);
    m_imgMotor->setPixmap(MotorImage::placeholder(QSize(240, 140)));
    form2->addRow("", m_imgMotor);
    form2->addRow("Tanggal Sewa:", m_tglSewa);
    form2->addRow("Durasi:", durasiLayout);
    form2->addRow("Tanggal Kembali:", m_tglKembali);

    leftLayout->addLayout(form2);
    leftLayout->addStretch();

    // ===== RIGHT: BIAYA =====
    auto *rightCard = new QFrame;
    rightCard->setObjectName("rentRight");
    rightCard->setStyleSheet("#rentRight { background: qlineargradient(x1:0,y1:0,x2:0,y2:1, "
                             "stop:0 #059669, stop:1 #0e7490); border-radius: 16px; }");
    PageStyle::softShadow(rightCard);
    rightCard->setFixedWidth(380);
    auto *rightLayout = new QVBoxLayout(rightCard);
    rightLayout->setContentsMargins(24, 24, 24, 24);
    rightLayout->setSpacing(14);

    auto *lblBiaya = new QLabel("💰 Kalkulasi Biaya");
    lblBiaya->setStyleSheet("color: white; font-size: 17px; font-weight: bold;");
    rightLayout->addWidget(lblBiaya);

    auto *line = new QFrame;
    line->setFrameShape(QFrame::HLine);
    line->setStyleSheet("background: rgba(255,255,255,0.2);");
    line->setFixedHeight(1);
    rightLayout->addWidget(line);

    auto *lblEst = new QLabel("Estimasi Total Biaya");
    lblEst->setStyleSheet("color: #cbd5e1; font-size: 12px;");
    rightLayout->addWidget(lblEst);

    m_lblEstimasi = new QLabel("Rp 0");
    m_lblEstimasi->setStyleSheet("color: #fbbf24; font-size: 32px; font-weight: bold;");
    rightLayout->addWidget(m_lblEstimasi);

    auto *btnHitung = new QPushButton("🔄  Hitung Ulang");
    btnHitung->setMinimumHeight(38);
    btnHitung->setCursor(Qt::PointingHandCursor);
    btnHitung->setStyleSheet("QPushButton { background: rgba(255,255,255,0.15); color: white; "
                             "border: 1px solid rgba(255,255,255,0.25); border-radius: 8px; "
                             "font-weight: 600; } QPushButton:hover { background: rgba(255,255,255,0.25); }");
    rightLayout->addWidget(btnHitung);

    rightLayout->addSpacing(8);

    auto *lblBayar = new QLabel("Uang Pembayaran (Rp)");
    lblBayar->setStyleSheet("color: #cbd5e1; font-size: 12px;");
    rightLayout->addWidget(lblBayar);

    m_pembayaran = new QLineEdit;
    m_pembayaran->setPlaceholderText("0");
    m_pembayaran->setMinimumHeight(38);
    m_pembayaran->setStyleSheet("QLineEdit { background: rgba(255,255,255,0.1); color: white; "
                                "border: 1px solid rgba(255,255,255,0.25); border-radius: 8px; "
                                "padding: 0 12px; font-size: 14px; }");
    rightLayout->addWidget(m_pembayaran);

    // Tombol cepat pengisian uang pembayaran
    auto *quickRow = new QHBoxLayout;
    quickRow->setSpacing(8);
    const QString quickStyle =
        "QPushButton { background: rgba(255,255,255,0.14); color: white; "
        "border: 1px solid rgba(255,255,255,0.25); border-radius: 8px; padding: 6px 10px; "
        "font-size: 12px; font-weight: 600; }"
        "QPushButton:hover { background: rgba(255,255,255,0.28); }";
    auto *btnPas = new QPushButton("Uang Pas");
    auto *btn50  = new QPushButton("50 rb");
    auto *btn100 = new QPushButton("100 rb");
    for (auto *b : {btnPas, btn50, btn100}) {
        b->setCursor(Qt::PointingHandCursor);
        b->setStyleSheet(quickStyle);
        quickRow->addWidget(b, 1);
    }
    rightLayout->addLayout(quickRow);
    connect(btnPas, &QPushButton::clicked, this, [this]{
        m_pembayaran->setText(QString::number(qint64(m_lastTotal)));
    });
    connect(btn50,  &QPushButton::clicked, this, [this]{ m_pembayaran->setText("50000"); });
    connect(btn100, &QPushButton::clicked, this, [this]{ m_pembayaran->setText("100000"); });

    m_lblKembalian = new QLabel("Kembalian: Rp 0");
    m_lblKembalian->setStyleSheet("color: #86efac; font-size: 13px; font-weight: 600;");
    rightLayout->addWidget(m_lblKembalian);

    rightLayout->addStretch();

    auto *btnSimpan = new QPushButton("✓  Simpan & Buat Nota");
    btnSimpan->setMinimumHeight(46);
    btnSimpan->setCursor(Qt::PointingHandCursor);
    btnSimpan->setStyleSheet("QPushButton { background: #16a34a; color: white; border: none; "
                             "border-radius: 10px; font-size: 14px; font-weight: bold; }"
                             "QPushButton:hover { background: #15803d; }");
    rightLayout->addWidget(btnSimpan);

    hLayout->addWidget(leftCard, 1);
    hLayout->addWidget(rightCard);
    mainLayout->addLayout(hLayout);

    // SIGNALS
    connect(m_cmbMotor, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &RentalWidget::onMotorChanged);
    connect(m_durasi, QOverload<int>::of(&QSpinBox::valueChanged), this, &RentalWidget::onHitungBiaya);
    connect(m_satuan, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &RentalWidget::onHitungBiaya);
    connect(btnHitung, &QPushButton::clicked, this, &RentalWidget::onHitungBiaya);

    // Tanggal kembali ikut berubah saat durasi, satuan, atau tanggal sewa diubah
    connect(m_durasi, QOverload<int>::of(&QSpinBox::valueChanged), this, &RentalWidget::updateTglKembali);
    connect(m_satuan, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &RentalWidget::updateTglKembali);
    connect(m_tglSewa, &QDateTimeEdit::dateTimeChanged, this, &RentalWidget::updateTglKembali);
    updateTglKembali();

    connect(m_pembayaran, &QLineEdit::textChanged, this, [this]{
        double bayar = m_pembayaran->text().toDouble();
        double kembali = bayar - m_lastTotal;
        m_lblKembalian->setText("Kembalian: Rp " + QLocale(QLocale::Indonesian).toString(qMax(0.0, kembali), 'f', 0));
    });

    connect(btnSimpan, &QPushButton::clicked, this, &RentalWidget::onSimpan);
}

void RentalWidget::refresh()
{
    loadMotorCombo();
    onHitungBiaya();
}

void RentalWidget::loadMotorCombo()
{
    m_cmbMotor->blockSignals(true);
    m_cmbMotor->clear();
    QSqlQuery q(Database::instance().db());
    q.exec("SELECT id, nama, plat, harga_sewa FROM motor WHERE status='Tersedia' ORDER BY nama");
    while (q.next()) {
        QString label = QString("%1 - %2").arg(q.value(1).toString(), q.value(2).toString());
        m_cmbMotor->addItem(label, q.value(0).toInt());
        m_cmbMotor->setItemData(m_cmbMotor->count()-1, q.value(3).toDouble(), Qt::UserRole + 1);
    }
    m_cmbMotor->blockSignals(false);
    onMotorChanged();
}

void RentalWidget::onMotorChanged()
{
    if (m_cmbMotor->count() == 0) {
        m_lblInfoMotor->setText("Tidak ada motor tersedia");
        m_imgMotor->setPixmap(MotorImage::placeholder(QSize(240, 140)));
        m_lastTotal = 0;
        m_lblEstimasi->setText("Rp 0");
        return;
    }
    m_imgMotor->setPixmap(MotorImage::cover(MotorImage::load(m_cmbMotor->currentData().toInt()),
                                            QSize(240, 140), 10));
    double harga = m_cmbMotor->currentData(Qt::UserRole + 1).toDouble();
    m_lblInfoMotor->setText("Harga sewa: Rp " + QLocale(QLocale::Indonesian).toString(harga, 'f', 0) + " / hari");
    onHitungBiaya();
}

void RentalWidget::updateTglKembali()
{
    const QDateTime mulai = m_tglSewa->dateTime();
    const int n = m_durasi->value();
    const QString satuan = m_satuan->currentText();

    QDateTime selesai = mulai;
    if (satuan == "Jam")         selesai = mulai.addSecs(qint64(n) * 3600);
    else if (satuan == "Hari")   selesai = mulai.addDays(n);
    else if (satuan == "Minggu") selesai = mulai.addDays(qint64(n) * 7);
    else if (satuan == "Tahun")  selesai = mulai.addYears(n);

    m_tglKembali->setDateTime(selesai);
}

double RentalWidget::hitungTotal()
{
    if (m_cmbMotor->count() == 0) return 0;
    double hargaHarian = m_cmbMotor->currentData(Qt::UserRole + 1).toDouble();
    int durasi = m_durasi->value();
    QString satuan = m_satuan->currentText();

    double faktor = 1.0;
    if (satuan == "Jam")        faktor = hargaHarian / 24.0;
    else if (satuan == "Hari")  faktor = hargaHarian;
    else if (satuan == "Minggu") faktor = hargaHarian * 7.0;
    else if (satuan == "Tahun") faktor = hargaHarian * 365.0;

    return durasi * faktor;
}

void RentalWidget::onHitungBiaya()
{
    m_lastTotal = hitungTotal();
    m_lblEstimasi->setText("Rp " + QLocale(QLocale::Indonesian).toString(m_lastTotal, 'f', 0));
    if (!m_pembayaran->text().isEmpty()) {
        double bayar = m_pembayaran->text().toDouble();
        double kembali = bayar - m_lastTotal;
        m_lblKembalian->setText("Kembalian: Rp " + QLocale(QLocale::Indonesian).toString(qMax(0.0, kembali), 'f', 0));
    }
}

void RentalWidget::onSimpan()
{
    if (m_cmbMotor->count() == 0) {
        QMessageBox::warning(this, "Peringatan", "Tidak ada motor tersedia.");
        return;
    }
    // VALIDASI VERIFIKASI DIRI
    if (m_penyewa->text().trimmed().isEmpty() || m_noHp->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Validasi", "Nama & No HP wajib diisi.");
        return;
    }
    if (m_nik->text().trimmed().length() != 16) {
        QMessageBox::warning(this, "Verifikasi Gagal", "NIK (KTP) harus terdiri dari 16 digit angka.");
        return;
    }
    if (m_noSim->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Verifikasi Gagal", "Nomor SIM C wajib diisi untuk verifikasi.");
        return;
    }
    if (m_tglKembali->dateTime() <= m_tglSewa->dateTime()) {
        QMessageBox::warning(this, "Validasi", "Tanggal kembali harus lebih besar dari tanggal sewa.");
        return;
    }
    double total = hitungTotal();
    double bayar = m_pembayaran->text().toDouble();
    if (bayar < total) {
        QMessageBox::warning(this, "Validasi", "Uang pembayaran kurang dari total biaya.");
        return;
    }

    int motorId = m_cmbMotor->currentData().toInt();
    QSqlQuery q(Database::instance().db());
    q.exec("SELECT ISNULL(MAX(id), 0) FROM penyewaan");
    int count = 1;
    if (q.next()) count = q.value(0).toInt() + 1;
    QString noTrx = QString("TRX-%1-%2").arg(QDate::currentDate().toString("yyyyMMdd")).arg(count, 4, 10, QChar('0'));

    // QUERY SIMPAN DENGAN KOLOM BARU
    q.prepare(R"(INSERT INTO penyewaan
        (no_transaksi, motor_id, penyewa, no_hp, alamat,
         tgl_sewa, tgl_kembali_rencana, durasi, satuan,
         biaya_sewa, denda, total, pembayaran, status, nik, no_sim, jaminan)
        OUTPUT INSERTED.id
        VALUES (?,?,?,?,?,?,?,?,?,?,0,?,?,'Aktif',?,?,?))");
    q.addBindValue(noTrx);
    q.addBindValue(motorId);
    q.addBindValue(m_penyewa->text().trimmed());
    q.addBindValue(m_noHp->text().trimmed());
    q.addBindValue(m_alamat->toPlainText().trimmed());
    q.addBindValue(Database::clean(m_tglSewa->dateTime()));
    q.addBindValue(Database::clean(m_tglKembali->dateTime()));
    q.addBindValue(m_durasi->value());
    q.addBindValue(m_satuan->currentText());
    q.addBindValue(total);
    q.addBindValue(total);
    q.addBindValue(bayar);
    q.addBindValue(m_nik->text().trimmed());
    q.addBindValue(m_noSim->text().trimmed().toUpper());
    q.addBindValue(m_jaminan->currentText());

    if (!q.exec() || !q.next()) {
        QMessageBox::critical(this, "Error", q.lastError().text());
        return;
    }
    m_lastRentalId = q.value(0).toInt();   // id dari OUTPUT INSERTED.id
    q.finish();

    QSqlQuery upd(Database::instance().db());
    upd.prepare("UPDATE motor SET status='Disewa' WHERE id=?");
    upd.addBindValue(motorId);
    upd.exec();

    QMessageBox::information(this, "Sukses", "Transaksi & Verifikasi berhasil disimpan.\nNo. Transaksi: " + noTrx);

    onTampilkanNota();

    // Reset
    m_penyewa->clear();
    m_noHp->clear();
    m_nik->clear();
    m_noSim->clear();
    m_alamat->clear();
    m_pembayaran->clear();
    m_durasi->setValue(1);
    m_tglSewa->setDateTime(QDateTime::currentDateTime());
    updateTglKembali();
    refresh();
}

void RentalWidget::onTampilkanNota()
{
    if (m_lastRentalId != -1) {
        NotaDialog dlg(m_lastRentalId, this);
        dlg.exec();
    }
}