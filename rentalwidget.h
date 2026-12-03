#ifndef RENTALWIDGET_H
#define RENTALWIDGET_H

#include <QWidget>

class QComboBox;
class QLineEdit;
class QTextEdit;
class QDateTimeEdit;
class QSpinBox;
class QLabel;
class QPushButton;

class RentalWidget : public QWidget
{
    Q_OBJECT
public:
    explicit RentalWidget(QWidget *parent = nullptr);
    void refresh();

private slots:
    void onMotorChanged();
    void onHitungBiaya();
    void updateTglKembali();   // tanggal kembali = tanggal sewa + durasi (jam/hari/minggu/tahun)
    void onSimpan();
    void onTampilkanNota();

private:
    void setupUi();
    void loadMotorCombo();
    double hitungTotal();

    QComboBox *m_cmbMotor = nullptr;

    // --- Data Penyewa ---
    QLineEdit *m_penyewa = nullptr;
    QLineEdit *m_noHp = nullptr;
    QLineEdit *m_nik = nullptr;       // BARU
    QLineEdit *m_noSim = nullptr;     // BARU
    QComboBox *m_jaminan = nullptr;   // BARU
    QTextEdit *m_alamat = nullptr;

    // --- Data Sewa ---
    QDateTimeEdit *m_tglSewa = nullptr;
    QDateTimeEdit *m_tglKembali = nullptr;
    QSpinBox *m_durasi = nullptr;
    QComboBox *m_satuan = nullptr;
    QLabel *m_lblInfoMotor = nullptr;
    QLabel *m_imgMotor = nullptr;   // foto motor yang dipilih
    QLabel *m_lblEstimasi = nullptr;
    QLineEdit *m_pembayaran = nullptr;
    QLabel *m_lblKembalian = nullptr;

    int m_lastRentalId = -1;
    double m_lastTotal = 0;
};

#endif // RENTALWIDGET_H