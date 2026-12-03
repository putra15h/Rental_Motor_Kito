#include "motorwidget.h"
#include "database.h"
#include "pagestyle.h"
#include "motorimage.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTableWidget>
#include <QHeaderView>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QDialog>
#include <QFormLayout>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QComboBox>
#include <QMessageBox>
#include <QSqlQuery>
#include <QSqlError>
#include <QLocale>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QPixmap>
#include <QIcon>
#include <QFrame>

namespace {

// Urutan kolom tabel
enum Col { ColId = 0, ColFoto, ColNama, ColPlat, ColTahun, ColHarga, ColStatus, ColCount };

// ===== Tampilan dialog Tambah/Edit Motor =====
QWidget* makeDialogHeader(const QString& title, const QString& subtitle)
{
    auto *head = new QFrame;
    head->setObjectName("dlgHead");
    head->setStyleSheet("#dlgHead { background: qlineargradient(x1:0,y1:0,x2:1,y2:0, "
                        "stop:0 #6366f1, stop:1 #a855f7); border: none; }");
    auto *h = new QHBoxLayout(head);
    h->setContentsMargins(24, 18, 24, 18);
    h->setSpacing(14);

    auto *badge = new QLabel;
    badge->setFixedSize(52, 52);
    badge->setAlignment(Qt::AlignCenter);
    badge->setPixmap(QPixmap(":/resources/motor_icon_white.png")
                         .scaledToWidth(32, Qt::SmoothTransformation));
    badge->setStyleSheet("background: rgba(255,255,255,0.22); border-radius: 26px;");
    h->addWidget(badge);

    auto *col = new QVBoxLayout;
    col->setSpacing(2);
    auto *t = new QLabel(title);
    t->setStyleSheet("color: white; font-size: 18px; font-weight: 800; background: transparent;");
    auto *st = new QLabel(subtitle);
    st->setStyleSheet("color: rgba(255,255,255,0.88); font-size: 12px; background: transparent;");
    col->addWidget(t);
    col->addWidget(st);
    h->addLayout(col, 1);
    return head;
}

QString dialogStyle()
{
    return QStringLiteral(R"(
        QDialog { background: #f8fafc; }
        QLabel { background: transparent; color: #334155; font-weight: 600; font-size: 13px; }
        QLineEdit, QSpinBox, QDoubleSpinBox {
            background: white; border: 1px solid #cbd5e1; border-radius: 10px;
            padding: 8px 12px; min-height: 22px; color: #0f172a; font-size: 13px; }
        QLineEdit:hover, QSpinBox:hover, QDoubleSpinBox:hover { border: 1px solid #a5b4fc; }
        QLineEdit:focus, QSpinBox:focus, QDoubleSpinBox:focus { border: 2px solid #6366f1; padding: 7px 11px; }
    )");
}

void styleDialogButtons(QDialogButtonBox *btns)
{
    if (auto *ok = btns->button(QDialogButtonBox::Ok)) {
        ok->setText("Simpan");
        ok->setCursor(Qt::PointingHandCursor);
        ok->setMinimumSize(110, 40);
        ok->setStyleSheet("QPushButton { background: qlineargradient(x1:0,y1:0,x2:1,y2:0, "
                          "stop:0 #6366f1, stop:1 #8b5cf6); color: white; border: none; "
                          "border-radius: 10px; font-weight: 700; font-size: 13px; padding: 0 20px; }"
                          "QPushButton:hover { background: #4f46e5; }");
    }
    if (auto *cancel = btns->button(QDialogButtonBox::Cancel)) {
        cancel->setText("Batal");
        cancel->setCursor(Qt::PointingHandCursor);
        cancel->setMinimumSize(96, 40);
        cancel->setStyleSheet("QPushButton { background: white; color: #475569; border: 1px solid #cbd5e1; "
                              "border-radius: 10px; font-weight: 600; font-size: 13px; padding: 0 18px; }"
                              "QPushButton:hover { background: #f1f5f9; }");
    }
}

// Susun kerangka dialog (header + isi). Mengembalikan layout isi tempat form & tombol diletakkan.
QVBoxLayout* setupDialogFrame(QDialog& dlg, const QString& title, const QString& subtitle)
{
    dlg.setMinimumWidth(460);
    dlg.setStyleSheet(dialogStyle());
    auto *outer = new QVBoxLayout(&dlg);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(0);
    outer->addWidget(makeDialogHeader(title, subtitle));
    auto *body = new QWidget;
    auto *lay = new QVBoxLayout(body);
    lay->setContentsMargins(26, 22, 26, 20);
    lay->setSpacing(16);
    outer->addWidget(body);
    return lay;
}

// Pratinjau foto + tombol Pilih/Hapus, dipakai di dialog Tambah & Edit Motor
class FotoPicker : public QWidget
{
public:
    enum State { Keep, Replace, Remove };

    explicit FotoPicker(const QPixmap& current, QWidget *parent = nullptr) : QWidget(parent)
    {
        auto *lay = new QVBoxLayout(this);
        lay->setContentsMargins(0, 0, 0, 0);
        lay->setSpacing(6);

        m_preview = new QLabel;
        m_preview->setFixedSize(280, 170);
        m_preview->setAlignment(Qt::AlignCenter);
        m_preview->setStyleSheet("background: white; border: 1px solid #e2e8f0; border-radius: 12px;");
        lay->addWidget(m_preview);

        auto *row = new QHBoxLayout;
        auto *btnPilih = new QPushButton("Pilih Foto...");
        auto *btnHapus = new QPushButton("Hapus Foto");
        btnPilih->setCursor(Qt::PointingHandCursor);
        btnHapus->setCursor(Qt::PointingHandCursor);
        btnPilih->setMinimumHeight(36);
        btnHapus->setMinimumHeight(36);
        btnPilih->setStyleSheet("QPushButton { background: #eef2ff; color: #4338ca; border: 1px solid #c7d2fe; "
                                "border-radius: 10px; font-weight: 700; padding: 0 16px; }"
                                "QPushButton:hover { background: #e0e7ff; }");
        btnHapus->setStyleSheet("QPushButton { background: #fff1f2; color: #be123c; border: 1px solid #fecdd3; "
                                "border-radius: 10px; font-weight: 600; padding: 0 16px; }"
                                "QPushButton:hover { background: #ffe4e6; }");
        row->addWidget(btnPilih);
        row->addWidget(btnHapus);
        row->addStretch();
        lay->addLayout(row);

        auto *hint = new QLabel("JPG / PNG, disarankan foto samping dengan latar polos");
        hint->setStyleSheet("color: #94a3b8; font-size: 11px; font-weight: 400;");
        lay->addWidget(hint);

        setPreview(current);

        connect(btnPilih, &QPushButton::clicked, this, [this] {
            const QString path = QFileDialog::getOpenFileName(
                this, "Pilih Foto Motor", QString(),
                "Gambar (*.png *.jpg *.jpeg *.jfif *.bmp *.gif *.webp);;Semua file (*.*)");
            if (path.isEmpty()) return;
            QString err;
            const QByteArray bytes = MotorImage::encodeFromFile(path, &err);
            if (bytes.isEmpty()) {
                QMessageBox::warning(this, "Foto Motor",
                    "File gambar tidak dapat dibaca.\n\n" + err +
                    "\n\nCoba simpan ulang gambar sebagai JPG atau PNG, lalu pilih lagi.");
                return;
            }
            m_bytes = bytes;
            m_state = Replace;
            QPixmap pm;
            pm.loadFromData(bytes);
            setPreview(pm);
        });
        connect(btnHapus, &QPushButton::clicked, this, [this] {
            m_bytes.clear();
            m_state = Remove;
            setPreview(QPixmap());
        });
    }

    State state() const { return m_state; }
    QByteArray bytes() const { return m_bytes; }

private:
    void setPreview(const QPixmap& pm)
    {
        m_preview->setPixmap(MotorImage::cover(pm, QSize(280, 170), 10));
    }

    QLabel *m_preview = nullptr;
    QByteArray m_bytes;
    State m_state = Keep;
};

} // namespace

MotorWidget::MotorWidget(QWidget *parent) : QWidget(parent)
{
    setupUi();
    refresh();
}

void MotorWidget::setupUi()
{
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(30, 25, 30, 25);
    mainLayout->setSpacing(16);

    mainLayout->addWidget(PageStyle::banner(":/resources/motor_icon_white.png", "Manajemen Data Motor",
        "Kelola armada: tambah, ubah, dan hapus data motor.", "#6366f1", "#a855f7", true));

    auto *toolbar = new QHBoxLayout;
    m_search = new QLineEdit;
    m_search->setPlaceholderText("🔍  Cari motor berdasarkan nama atau plat...");
    m_search->setMinimumHeight(40);
    m_search->setStyleSheet("QLineEdit { background: white; border: 1px solid #cbd5e1; "
                            "border-radius: 8px; padding: 0 12px; font-size: 13px; }"
                            "QLineEdit:focus { border: 1px solid #2563eb; }");

    auto *lblSatuan = new QLabel("Lihat harga per:");
    lblSatuan->setStyleSheet("color: #475569; font-weight: 600; background: transparent;");

    m_cmbSatuanHarga = new QComboBox;
    m_cmbSatuanHarga->addItems({"Jam", "Hari", "Minggu", "Tahun"});
    m_cmbSatuanHarga->setCurrentIndex(1);   // default: per hari (sesuai data tersimpan)
    m_cmbSatuanHarga->setMinimumHeight(40);
    m_cmbSatuanHarga->setMinimumWidth(110);
    m_cmbSatuanHarga->setCursor(Qt::PointingHandCursor);

    auto *btnTambah = new QPushButton("＋  Tambah Motor");
    btnTambah->setMinimumHeight(40);
    btnTambah->setCursor(Qt::PointingHandCursor);
    btnTambah->setStyleSheet("QPushButton { background: #2563eb; color: white; border: none; "
                             "border-radius: 8px; padding: 0 18px; font-weight: 600; }"
                             "QPushButton:hover { background: #1d4ed8; }");

    auto *btnEdit = new QPushButton("✎  Edit");
    btnEdit->setMinimumHeight(40);
    btnEdit->setCursor(Qt::PointingHandCursor);
    btnEdit->setStyleSheet("QPushButton { background: #f59e0b; color: white; border: none; "
                           "border-radius: 8px; padding: 0 18px; font-weight: 600; }"
                           "QPushButton:hover { background: #d97706; }");

    auto *btnHapus = new QPushButton("🗑  Hapus");
    btnHapus->setMinimumHeight(40);
    btnHapus->setCursor(Qt::PointingHandCursor);
    btnHapus->setStyleSheet("QPushButton { background: #dc2626; color: white; border: none; "
                            "border-radius: 8px; padding: 0 18px; font-weight: 600; }"
                            "QPushButton:hover { background: #b91c1c; }");

    toolbar->addWidget(m_search, 1);
    toolbar->addWidget(lblSatuan);
    toolbar->addWidget(m_cmbSatuanHarga);
    toolbar->addWidget(btnTambah);
    toolbar->addWidget(btnEdit);
    toolbar->addWidget(btnHapus);
    mainLayout->addLayout(toolbar);

    m_table = new QTableWidget;
    m_table->setColumnCount(ColCount);
    m_table->setHorizontalHeaderLabels({"ID", "Foto", "Nama Motor", "Plat Nomor", "Tahun", "Harga Sewa", "Status"});
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(ColFoto, QHeaderView::Fixed);
    m_table->setColumnWidth(ColFoto, 104);
    m_table->setIconSize(QSize(80, 52));
    m_table->verticalHeader()->setDefaultSectionSize(62);
    m_table->verticalHeader()->setVisible(false);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(true);
    m_table->setStyleSheet(PageStyle::tableStyle("#ede9fe", "#5b21b6", "#faf5ff", "#ddd6fe"));
    m_table->setMinimumHeight(360);   // tabel tidak terjepit; jika jendela pendek, halaman bisa di-scroll
    m_table->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    mainLayout->addWidget(m_table, 1);

    connect(m_search, &QLineEdit::textChanged, this, &MotorWidget::onSearch);
    connect(m_cmbSatuanHarga, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this]{ updateHargaColumn(); });
    connect(btnTambah, &QPushButton::clicked, this, &MotorWidget::onTambah);
    connect(btnEdit, &QPushButton::clicked, this, &MotorWidget::onEdit);
    connect(btnHapus, &QPushButton::clicked, this, &MotorWidget::onHapus);
}

void MotorWidget::refresh()
{
    loadData(m_search->text());
}

void MotorWidget::loadData(const QString& filter)
{
    QSqlQuery q(Database::instance().db());
    if (filter.isEmpty()) {
        q.exec("SELECT id, nama, plat, tahun, harga_sewa, status FROM motor ORDER BY id");
    } else {
        q.prepare("SELECT id, nama, plat, tahun, harga_sewa, status FROM motor "
                  "WHERE nama LIKE ? OR plat LIKE ? ORDER BY id");
        q.addBindValue("%" + filter + "%");
        q.addBindValue("%" + filter + "%");
        q.exec();
    }

    m_table->setRowCount(0);
    int row = 0;
    while (q.next()) {
        m_table->insertRow(row);

        auto *itemId = new QTableWidgetItem(q.value(0).toString());
        auto *itemFoto = new QTableWidgetItem;   // ikon diisi setelah query utama selesai dibaca
        auto *itemNama = new QTableWidgetItem(q.value(1).toString());
        auto *itemPlat = new QTableWidgetItem(q.value(2).toString());
        auto *itemTahun = new QTableWidgetItem(q.value(3).toString());
        // Harga tersimpan per HARI; disimpan di data item agar bisa dikonversi ke satuan lain
        auto *itemHarga = new QTableWidgetItem;
        itemHarga->setData(Qt::UserRole, q.value(4).toDouble());
        auto *itemStatus = new QTableWidgetItem(q.value(5).toString());

        itemStatus->setForeground(q.value(5).toString() == "Tersedia"
                                      ? QColor("#16a34a") : QColor("#dc2626"));

        m_table->setItem(row, ColId, itemId);
        m_table->setItem(row, ColFoto, itemFoto);
        m_table->setItem(row, ColNama, itemNama);
        m_table->setItem(row, ColPlat, itemPlat);
        m_table->setItem(row, ColTahun, itemTahun);
        m_table->setItem(row, ColHarga, itemHarga);
        m_table->setItem(row, ColStatus, itemStatus);
        row++;
    }
    q.finish();   // selesaikan query utama dulu (SQL Server tidak mengizinkan query lain saat hasil belum habis dibaca)

    for (int r = 0; r < m_table->rowCount(); ++r) {
        const int motorId = m_table->item(r, ColId)->text().toInt();
        m_table->item(r, ColFoto)->setIcon(
            QIcon(MotorImage::cover(MotorImage::load(motorId), QSize(80, 52), 6)));
    }

    m_table->setColumnHidden(0, false);
    updateHargaColumn();
}

void MotorWidget::updateHargaColumn()
{
    // Konversi sama dengan perhitungan biaya di halaman Penyewaan:
    // jam = harga/24, hari = harga, minggu = harga x 7, tahun = harga x 365
    const QString satuan = m_cmbSatuanHarga->currentText();
    double faktor = 1.0;
    if (satuan == "Jam")         faktor = 1.0 / 24.0;
    else if (satuan == "Minggu") faktor = 7.0;
    else if (satuan == "Tahun")  faktor = 365.0;

    if (auto *hdr = m_table->horizontalHeaderItem(ColHarga))
        hdr->setText("Harga Sewa / " + satuan);

    const QLocale idr(QLocale::Indonesian);
    for (int r = 0; r < m_table->rowCount(); ++r) {
        if (auto *it = m_table->item(r, ColHarga)) {
            const double hargaHari = it->data(Qt::UserRole).toDouble();
            it->setText("Rp " + idr.toString(hargaHari * faktor, 'f', 0));
        }
    }
}

void MotorWidget::onSearch(const QString& text)
{
    loadData(text);
}

void MotorWidget::onTambah()
{
    QDialog dlg(this);
    dlg.setWindowTitle("Tambah Motor");
    auto *layout = setupDialogFrame(dlg, "Tambah Motor Baru", "Isi data armada dan unggah foto motornya");
    auto *form = new QFormLayout;
    form->setHorizontalSpacing(18);
    form->setVerticalSpacing(14);
    form->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);

    auto *nama = new QLineEdit;
    auto *plat = new QLineEdit;
    auto *tahun = new QSpinBox;
    tahun->setRange(1980, 2100);
    tahun->setValue(2024);
    auto *harga = new QDoubleSpinBox;
    harga->setRange(0, 10000000);
    harga->setDecimals(0);
    harga->setSingleStep(5000);
    harga->setValue(50000);
    harga->setPrefix("Rp ");

    form->addRow("Nama Motor:", nama);
    form->addRow("Plat Nomor:", plat);
    form->addRow("Tahun:", tahun);
    form->addRow("Harga Sewa / Hari:", harga);

    auto *foto = new FotoPicker(QPixmap());
    form->addRow("Foto Motor:", foto);

    layout->addLayout(form);

    auto *btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    layout->addWidget(btns);

    styleDialogButtons(btns);
    connect(btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);

    if (dlg.exec() == QDialog::Accepted) {
        if (nama->text().trimmed().isEmpty() || plat->text().trimmed().isEmpty()) {
            QMessageBox::warning(this, "Validasi", "Nama dan plat nomor wajib diisi!");
            return;
        }
        QSqlQuery q(Database::instance().db());
        q.prepare("INSERT INTO motor (nama, plat, tahun, harga_sewa, status) "
                  "OUTPUT INSERTED.id VALUES (?, ?, ?, ?, 'Tersedia')");
        q.addBindValue(nama->text().trimmed());
        q.addBindValue(plat->text().trimmed().toUpper());
        q.addBindValue(tahun->value());
        q.addBindValue(harga->value());
        if (!q.exec() || !q.next()) {
            QMessageBox::critical(this, "Error", "Gagal menyimpan: " + q.lastError().text());
            return;
        }
        const int newId = q.value(0).toInt();
        q.finish();

        QString fotoErr;
        const bool fotoOk = (foto->state() != FotoPicker::Replace)
                            || MotorImage::save(newId, foto->bytes(), &fotoErr);
        if (fotoOk)
            QMessageBox::information(this, "Sukses", "Data motor berhasil ditambahkan.");
        else
            QMessageBox::warning(this, "Foto Gagal Disimpan",
                                 "Data motor tersimpan, tetapi foto gagal disimpan:\n" + fotoErr);
        refresh();
    }
}

void MotorWidget::onEdit()
{
    int row = m_table->currentRow();
    if (row < 0) {
        QMessageBox::warning(this, "Peringatan", "Pilih motor yang ingin diedit.");
        return;
    }

    int id = m_table->item(row, 0)->text().toInt();

    QSqlQuery get(Database::instance().db());
    get.prepare("SELECT nama, plat, tahun, harga_sewa FROM motor WHERE id=?");
    get.addBindValue(id);
    if (!get.exec() || !get.next()) return;

    QDialog dlg(this);
    dlg.setWindowTitle("Edit Motor");
    auto *layout = setupDialogFrame(dlg, "Edit Data Motor", "Perbarui informasi atau ganti foto motor");
    auto *form = new QFormLayout;
    form->setHorizontalSpacing(18);
    form->setVerticalSpacing(14);
    form->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);

    auto *nama = new QLineEdit(get.value(0).toString());
    auto *plat = new QLineEdit(get.value(1).toString());
    auto *tahun = new QSpinBox;
    tahun->setRange(1980, 2100);
    tahun->setValue(get.value(2).toInt());
    auto *harga = new QDoubleSpinBox;
    harga->setRange(0, 10000000);
    harga->setDecimals(0);
    harga->setSingleStep(5000);
    harga->setPrefix("Rp ");
    harga->setValue(get.value(3).toDouble());

    form->addRow("Nama Motor:", nama);
    form->addRow("Plat Nomor:", plat);
    form->addRow("Tahun:", tahun);
    form->addRow("Harga Sewa / Hari:", harga);

    get.finish();   // tutup query data motor sebelum mengambil foto dari database
    auto *foto = new FotoPicker(MotorImage::load(id));
    form->addRow("Foto Motor:", foto);

    layout->addLayout(form);
    auto *btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    layout->addWidget(btns);
    styleDialogButtons(btns);
    connect(btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);

    if (dlg.exec() == QDialog::Accepted) {
        QSqlQuery q(Database::instance().db());
        q.prepare("UPDATE motor SET nama=?, plat=?, tahun=?, harga_sewa=? WHERE id=?");
        q.addBindValue(nama->text().trimmed());
        q.addBindValue(plat->text().trimmed().toUpper());
        q.addBindValue(tahun->value());
        q.addBindValue(harga->value());
        q.addBindValue(id);
        if (!q.exec()) {
            QMessageBox::critical(this, "Error", "Gagal update: " + q.lastError().text());
            return;
        }
        if (foto->state() != FotoPicker::Keep) {
            QString fotoErr;
            const QByteArray data = (foto->state() == FotoPicker::Replace) ? foto->bytes() : QByteArray();
            if (!MotorImage::save(id, data, &fotoErr))
                QMessageBox::warning(this, "Foto Gagal Disimpan",
                                     "Data motor tersimpan, tetapi foto gagal disimpan:\n" + fotoErr);
        }
        QMessageBox::information(this, "Sukses", "Data motor berhasil diperbarui.");
        refresh();
    }
}

void MotorWidget::onHapus()
{
    int row = m_table->currentRow();
    if (row < 0) {
        QMessageBox::warning(this, "Peringatan", "Pilih motor yang ingin dihapus.");
        return;
    }

    int id = m_table->item(row, ColId)->text().toInt();
    QString nama = m_table->item(row, ColNama)->text();
    QString status = m_table->item(row, ColStatus)->text();

    if (status == "Disewa") {
        QMessageBox::warning(this, "Tidak Bisa Hapus",
                             "Motor sedang disewa, tidak dapat dihapus.");
        return;
    }

    // Motor yang punya riwayat penyewaan tidak boleh dihapus (relasi di SQL Server)
    QSqlQuery cek(Database::instance().db());
    cek.prepare("SELECT COUNT(*) FROM penyewaan WHERE motor_id=?");
    cek.addBindValue(id);
    if (cek.exec() && cek.next() && cek.value(0).toInt() > 0) {
        QMessageBox::warning(this, "Tidak Bisa Hapus",
                             "Motor ini memiliki riwayat penyewaan sehingga tidak dapat dihapus.");
        return;
    }

    if (QMessageBox::question(this, "Konfirmasi",
                              QString("Yakin ingin menghapus motor '%1'?").arg(nama)) != QMessageBox::Yes)
        return;

    QSqlQuery q(Database::instance().db());
    q.prepare("DELETE FROM motor WHERE id=?");
    q.addBindValue(id);
    if (q.exec()) {
        MotorImage::invalidate(id);
        QMessageBox::information(this, "Sukses", "Motor berhasil dihapus.");
        refresh();
    } else {
        QMessageBox::critical(this, "Error", q.lastError().text());
    }
}