#ifndef LAPORANWIDGET_H
#define LAPORANWIDGET_H

#include <QWidget>

class QComboBox;
class QTableWidget;
class QLabel;
class QPushButton;

class LaporanWidget : public QWidget
{
    Q_OBJECT
public:
    explicit LaporanWidget(QWidget *parent = nullptr);
    void refresh();

private slots:
    void onFilterChanged();
    void onCetakPDF();

private:
    void setupUi();
    void loadData();

    QComboBox *m_cmbBulan = nullptr;
    QComboBox *m_cmbTahun = nullptr;
    QTableWidget *m_table = nullptr;
    QLabel *m_lblTotalTransaksi = nullptr;
    QLabel *m_lblTotalPendapatan = nullptr;
    QLabel *m_lblTotalDenda = nullptr;
};

#endif // LAPORANWIDGET_H