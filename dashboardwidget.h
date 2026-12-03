#ifndef DASHBOARDWIDGET_H
#define DASHBOARDWIDGET_H

#include <QWidget>

class QLabel;
class QChartView; // <-- Forward declaration untuk QtCharts
class QTableWidget;

class DashboardWidget : public QWidget
{
    Q_OBJECT
public:
    explicit DashboardWidget(QWidget *parent = nullptr);
    void refresh();

private:
    // Fungsi untuk membuat kartu statistik
    QWidget* createStatCard(const QString& title, const QString& icon,
                            const QString& color1, const QString& color2,
                            QLabel*& valueLabel);

    // Fungsi untuk merender grafik batang
    void updateChart();

    // Tabel transaksi terbaru (di bawah grafik)
    void updateRecent();

    // Komponen label untuk kartu
    QLabel *m_lblTotalMotor = nullptr;
    QLabel *m_lblTersedia = nullptr;
    QLabel *m_lblDisewa = nullptr;
    QLabel *m_lblTransaksi = nullptr;
    QLabel *m_lblPendapatan = nullptr;

    // Komponen untuk grafik
    QChartView *m_chartView = nullptr;
    QTableWidget *m_recent = nullptr;
};

#endif // DASHBOARDWIDGET_H