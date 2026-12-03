#ifndef MAPWIDGET_H
#define MAPWIDGET_H

#include <QWidget>
#include <QHash>
#include <QList>
#include <QPixmap>
#include <QPointF>
#include <QSet>
#include <QColor>

class QNetworkAccessManager;
class QPushButton;

/*
 * Peta sederhana berbasis tile OpenStreetMap (slippy map).
 * - Geser dengan drag mouse, zoom dengan scroll / tombol + dan -
 * - Menampilkan penanda (marker) motor dan garis rute (track)
 * Tile diunduh lewat Qt6::Network dan disimpan di cache disk.
 */
class MapWidget : public QWidget
{
    Q_OBJECT
public:
    struct Marker {
        int     id = 0;
        QString label;
        double  lat = 0;
        double  lon = 0;
        QColor  color = QColor("#16a34a");
        bool    selected = false;
    };

    explicit MapWidget(QWidget *parent = nullptr);

    void setMarkers(const QList<Marker>& markers);
    void setTrack(const QList<QPointF>& lonLatPoints);   // x = longitude, y = latitude
    void centerOn(double lat, double lon, int zoom = -1);
    void fitToMarkers();

signals:
    void markerClicked(int id);

protected:
    void paintEvent(QPaintEvent *) override;
    void resizeEvent(QResizeEvent *) override;
    void mousePressEvent(QMouseEvent *) override;
    void mouseMoveEvent(QMouseEvent *) override;
    void mouseReleaseEvent(QMouseEvent *) override;
    void mouseDoubleClickEvent(QMouseEvent *) override;
    void wheelEvent(QWheelEvent *) override;

private:
    // Konversi koordinat <-> piksel dunia pada level zoom tertentu
    static QPointF project(double lat, double lon, int zoom);
    static QPointF unproject(const QPointF& world, int zoom);   // x = lon, y = lat

    QPointF toScreen(double lat, double lon) const;
    QPixmap tile(int z, int x, int y);
    void requestTile(int z, int x, int y, const QString& key, int attempt = 0);
    static QString tileUrl(int server, int z, int x, int y);
    void setZoom(int z, const QPointF& anchor);
    void layoutButtons();

    QNetworkAccessManager *m_net = nullptr;
    QHash<QString, QPixmap> m_tiles;
    QSet<QString> m_pending;
    QHash<QString, qint64> m_failedAt;   // tile yang gagal diunduh (coba lagi setelah jeda)
    int     m_server = 0;                // server tile yang terakhir berhasil
    QString m_status;                    // pesan kesalahan terakhir (kosong = normal)

    double m_lat = -6.2088;
    double m_lon = 106.8456;
    int    m_zoom = 12;

    QList<Marker> m_markers;
    QList<QPointF> m_track;

    bool    m_dragging = false;
    bool    m_moved = false;
    QPoint  m_pressPos;
    QPoint  m_lastPos;

    QPushButton *m_btnIn = nullptr;
    QPushButton *m_btnOut = nullptr;
};

#endif // MAPWIDGET_H
