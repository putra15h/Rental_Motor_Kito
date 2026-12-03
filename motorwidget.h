#ifndef MOTORWIDGET_H
#define MOTORWIDGET_H

#include <QWidget>

class QTableWidget;
class QLineEdit;
class QPushButton;
class QComboBox;

class MotorWidget : public QWidget
{
    Q_OBJECT
public:
    explicit MotorWidget(QWidget *parent = nullptr);
    void refresh();

private slots:
    void onTambah();
    void onEdit();
    void onHapus();
    void onSearch(const QString& text);

private:
    void setupUi();
    void loadData(const QString& filter = "");
    void updateHargaColumn();   // tampilkan kolom harga sesuai satuan terpilih (jam/hari/minggu/tahun)

    QTableWidget *m_table = nullptr;
    QLineEdit *m_search = nullptr;
    QComboBox *m_cmbSatuanHarga = nullptr;
};

#endif // MOTORWIDGET_H