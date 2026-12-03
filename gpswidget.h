#ifndef GPSWIDGET_H
#define GPSWIDGET_H

#include <QWidget>
#include <QDateTime>
#include <QHash>
#include <QList>

class QTableWidget;
class QPushButton;
class QCheckBox;
class QLabel;
class QTimer;
class MapWidget;

/*
 * Halaman "Pelacakan GPS":
 *  - daftar motor + posisi terakhir (tabel gps_lokasi)
 *  - peta OpenStreetMap dengan penanda tiap motor
 *  - rute pergerakan motor terpilih (tabel gps_riwayat)
 *  - input lokasi manual / simulasi pergerakan
 * Alat GPS tracker sungguhan cukup memanggil stored procedure
 * dbo.sp_UpdateLokasiGPS; halaman ini otomatis memuat ulang tiap 5 detik.
 */
class GpsWidget : public QWidget
{
    Q_OBJECT
public:
    explicit GpsWidget(QWidget *parent = nullptr);
    void refresh();

protected:
    void showEvent(QShowEvent *e) override;
    void hideEvent(QHideEvent *e) override;

private slots:
    void onSelectionChanged();
    void onPerbaruiLokasi();
    void onToggleSimulasi(bool on);
    void onGoogleMaps();

private:
    struct Row {
        int id = 0;
        QString nama, plat, status;
        bool hasLoc = false;
        double lat = 0, lon = 0, kec = 0;
        QDateTime waktu;
    };

    void setupUi();
    void updateMarkers();
    void updateDetail();
    void loadTrack();
    void stepSimulasi();
    const Row* selectedRow() const;
    bool kirimLokasi(int motorId, double lat, double lon, double kec, QString* error = nullptr);

    QList<Row> m_rows;
    int m_selectedId = -1;
    bool m_fitted = false;

    QTableWidget *m_table = nullptr;
    MapWidget *m_map = nullptr;
    QLabel *m_lblDetail = nullptr;
    QLabel *m_lblInfo = nullptr;
    QCheckBox *m_chkRute = nullptr;
    QPushButton *m_btnSim = nullptr;

    QTimer *m_timerRefresh = nullptr;
    QTimer *m_timerSim = nullptr;
    QHash<int, double> m_heading;   // arah gerak per motor (radian) untuk simulasi
};

#endif // GPSWIDGET_H
