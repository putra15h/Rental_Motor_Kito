#include "mapwidget.h"

#include <QPainter>
#include <QPainterPath>
#include <QPolygonF>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QPushButton>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QNetworkDiskCache>
#include <QStandardPaths>
#include <QUrl>
#include <QFontMetrics>
#include <QDateTime>
#include <QTimer>
#include <QSslSocket>
#include <QDebug>
#include <QtMath>
#include <cmath>
#include <algorithm>

static const int    kTileSize = 256;
static const int    kMinZoom  = 3;
static const int    kMaxZoom  = 18;

// Server tile: jika satu gagal, otomatis dicoba server berikutnya.
struct TileServer { const char *url; const char *attr; };
static const TileServer kServers[] = {
    { "https://tile.openstreetmap.org/{z}/{x}/{y}.png",
      "\xC2\xA9 OpenStreetMap contributors" },
    { "https://a.basemaps.cartocdn.com/rastertiles/voyager/{z}/{x}/{y}.png",
      "\xC2\xA9 OpenStreetMap contributors \xC2\xA9 CARTO" },
    { "https://server.arcgisonline.com/ArcGIS/rest/services/World_Street_Map/MapServer/tile/{z}/{y}/{x}",
      "Tiles \xC2\xA9 Esri" },
};
static const int kServerCount = int(sizeof(kServers) / sizeof(kServers[0]));
static const double kPi       = 3.14159265358979323846;

MapWidget::MapWidget(QWidget *parent) : QWidget(parent)
{
    setMinimumSize(360, 300);
    setMouseTracking(false);
    setCursor(Qt::OpenHandCursor);
    setAutoFillBackground(false);

    m_net = new QNetworkAccessManager(this);
    auto *cache = new QNetworkDiskCache(this);
    cache->setCacheDirectory(QStandardPaths::writableLocation(QStandardPaths::CacheLocation) + "/tiles");
    cache->setMaximumCacheSize(100LL * 1024 * 1024);
    m_net->setCache(cache);

    const QString btnStyle =
        "QPushButton { background: white; color: #0f172a; border: 1px solid #cbd5e1; "
        "border-radius: 8px; font-size: 18px; font-weight: bold; }"
        "QPushButton:hover { background: #eff6ff; }";

    m_btnIn = new QPushButton("+", this);
    m_btnOut = new QPushButton(QString::fromUtf8("\xE2\x88\x92"), this);   // tanda minus
    for (auto *b : {m_btnIn, m_btnOut}) {
        b->setFixedSize(36, 36);
        b->setCursor(Qt::PointingHandCursor);
        b->setStyleSheet(btnStyle);
    }
    connect(m_btnIn, &QPushButton::clicked, this, [this]{
        setZoom(m_zoom + 1, QPointF(width() / 2.0, height() / 2.0));
    });
    connect(m_btnOut, &QPushButton::clicked, this, [this]{
        setZoom(m_zoom - 1, QPointF(width() / 2.0, height() / 2.0));
    });
    layoutButtons();
}

// ---------------------------------------------------------------- proyeksi --

QPointF MapWidget::project(double lat, double lon, int zoom)
{
    lat = std::clamp(lat, -85.0511, 85.0511);
    const double scale = double(kTileSize) * double(1 << zoom);
    const double x = (lon + 180.0) / 360.0 * scale;
    const double latRad = lat * kPi / 180.0;
    const double y = (1.0 - std::asinh(std::tan(latRad)) / kPi) / 2.0 * scale;
    return QPointF(x, y);
}

QPointF MapWidget::unproject(const QPointF& world, int zoom)
{
    const double scale = double(kTileSize) * double(1 << zoom);
    const double lon = world.x() / scale * 360.0 - 180.0;
    const double n = kPi * (1.0 - 2.0 * world.y() / scale);
    const double lat = std::atan(std::sinh(n)) * 180.0 / kPi;
    return QPointF(lon, lat);
}

QPointF MapWidget::toScreen(double lat, double lon) const
{
    const QPointF w = project(lat, lon, m_zoom);
    const QPointF c = project(m_lat, m_lon, m_zoom);
    return QPointF(width() / 2.0 + (w.x() - c.x()), height() / 2.0 + (w.y() - c.y()));
}

// ------------------------------------------------------------------- API ----

void MapWidget::setMarkers(const QList<Marker>& markers)
{
    m_markers = markers;
    update();
}

void MapWidget::setTrack(const QList<QPointF>& lonLatPoints)
{
    m_track = lonLatPoints;
    update();
}

void MapWidget::centerOn(double lat, double lon, int zoom)
{
    m_lat = std::clamp(lat, -85.0, 85.0);
    m_lon = lon;
    if (zoom >= 0) m_zoom = std::clamp(zoom, kMinZoom, kMaxZoom);
    update();
}

void MapWidget::fitToMarkers()
{
    if (m_markers.isEmpty()) return;
    if (m_markers.size() == 1) {
        centerOn(m_markers[0].lat, m_markers[0].lon, 15);
        return;
    }

    double minLat = 90, maxLat = -90, minLon = 180, maxLon = -180;
    for (const auto& m : std::as_const(m_markers)) {
        minLat = std::min(minLat, m.lat);  maxLat = std::max(maxLat, m.lat);
        minLon = std::min(minLon, m.lon);  maxLon = std::max(maxLon, m.lon);
    }

    const double availW = std::max(200, width() - 140);
    const double availH = std::max(150, height() - 140);
    int z = kMaxZoom - 1;
    for (; z > kMinZoom; --z) {
        const QPointF a = project(maxLat, minLon, z);
        const QPointF b = project(minLat, maxLon, z);
        if (std::abs(b.x() - a.x()) <= availW && std::abs(b.y() - a.y()) <= availH)
            break;
    }
    centerOn((minLat + maxLat) / 2.0, (minLon + maxLon) / 2.0, z);
}

void MapWidget::setZoom(int z, const QPointF& anchor)
{
    z = std::clamp(z, kMinZoom, kMaxZoom);
    if (z == m_zoom) return;

    // Pertahankan titik di bawah kursor tetap di tempatnya
    const QPointF sc(width() / 2.0, height() / 2.0);
    const QPointF c = project(m_lat, m_lon, m_zoom);
    const QPointF anchorGeo = unproject(c + (anchor - sc), m_zoom);   // x = lon, y = lat

    m_zoom = z;

    const QPointF anchorWorld = project(anchorGeo.y(), anchorGeo.x(), m_zoom);
    const QPointF newCenter = unproject(anchorWorld - (anchor - sc), m_zoom);
    m_lon = newCenter.x();
    m_lat = std::clamp(newCenter.y(), -85.0, 85.0);
    update();
}

void MapWidget::layoutButtons()
{
    m_btnIn->move(12, 12);
    m_btnOut->move(12, 54);
}

// ------------------------------------------------------------------ tile ----

QString MapWidget::tileUrl(int server, int z, int x, int y)
{
    QString u = QString::fromLatin1(kServers[server % kServerCount].url);
    u.replace("{z}", QString::number(z));
    u.replace("{x}", QString::number(x));
    u.replace("{y}", QString::number(y));
    return u;
}

QPixmap MapWidget::tile(int z, int x, int y)
{
    const QString key = QString("%1/%2/%3").arg(z).arg(x).arg(y);
    auto it = m_tiles.constFind(key);
    if (it != m_tiles.constEnd()) return it.value();

    // Tile yang baru saja gagal: tunggu 10 detik sebelum mencoba lagi
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    auto f = m_failedAt.constFind(key);
    if (f != m_failedAt.constEnd() && now - f.value() < 10000)
        return QPixmap();

    if (!m_pending.contains(key) && m_pending.size() < 40)
        requestTile(z, x, y, key);
    return QPixmap();
}

void MapWidget::requestTile(int z, int x, int y, const QString& key, int attempt)
{
    m_pending.insert(key);

    const int server = (m_server + attempt) % kServerCount;
    QNetworkRequest req(QUrl(tileUrl(server, z, x, y)));
    req.setRawHeader("User-Agent", "KitoRentalMotor/1.0 (aplikasi desktop rental motor)");
    req.setAttribute(QNetworkRequest::CacheLoadControlAttribute, QNetworkRequest::PreferCache);
    req.setTransferTimeout(8000);   // jangan menggantung bila jaringan lambat/terblokir

    QNetworkReply *reply = m_net->get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply, key, z, x, y, attempt, server]{
        reply->deleteLater();

        QString err;
        if (reply->error() == QNetworkReply::NoError) {
            QPixmap pm;
            if (pm.loadFromData(reply->readAll())) {
                m_pending.remove(key);
                m_failedAt.remove(key);
                m_server = server;
                m_status.clear();
                if (m_tiles.size() > 400) m_tiles.clear();
                m_tiles.insert(key, pm);
                update();
                return;
            }
            err = "Data tile tidak valid";
        } else {
            err = reply->errorString();
        }

        m_status = err;
        qWarning().noquote() << "[Peta] gagal memuat" << reply->url().toString() << "-" << err;

        if (attempt + 1 < kServerCount) {            // coba server berikutnya
            requestTile(z, x, y, key, attempt + 1);
            return;
        }
        m_pending.remove(key);
        m_failedAt.insert(key, QDateTime::currentMSecsSinceEpoch());
        QTimer::singleShot(10500, this, [this]{ update(); });   // gambar ulang -> coba lagi
        update();
    });
}

// ----------------------------------------------------------------- paint ----

void MapWidget::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.fillRect(rect(), QColor("#e2e8f0"));

    // --- tile peta ---
    const QPointF c = project(m_lat, m_lon, m_zoom);
    const double tlx = c.x() - width() / 2.0;
    const double tly = c.y() - height() / 2.0;
    const int n = 1 << m_zoom;

    const int x0 = int(std::floor(tlx / kTileSize));
    const int x1 = int(std::floor((tlx + width()) / kTileSize));
    const int y0 = int(std::floor(tly / kTileSize));
    const int y1 = int(std::floor((tly + height()) / kTileSize));

    p.setPen(QColor("#cbd5e1"));
    for (int ty = y0; ty <= y1; ++ty) {
        if (ty < 0 || ty >= n) continue;
        for (int tx = x0; tx <= x1; ++tx) {
            const int wrapped = ((tx % n) + n) % n;
            const QPointF target(tx * kTileSize - tlx, ty * kTileSize - tly);
            const QPixmap pm = tile(m_zoom, wrapped, ty);
            if (!pm.isNull())
                p.drawPixmap(target, pm);
            else
                p.drawRect(QRectF(target, QSizeF(kTileSize, kTileSize)));
        }
    }

    // --- rute (track) ---
    if (m_track.size() >= 2) {
        QPolygonF poly;
        for (const QPointF& pt : std::as_const(m_track))
            poly << toScreen(pt.y(), pt.x());

        p.setPen(QPen(QColor(37, 99, 235, 210), 4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPolyline(poly);

        p.setPen(QPen(Qt::white, 2));
        p.setBrush(QColor("#2563eb"));
        for (const QPointF& s : std::as_const(poly))
            p.drawEllipse(s, 4.0, 4.0);
    }

    // --- marker (yang terpilih digambar paling akhir) ---
    QFont labelFont = font();
    labelFont.setPointSize(9);
    labelFont.setBold(true);
    p.setFont(labelFont);
    const QFontMetrics fm(labelFont);

    auto drawMarker = [&](const Marker& m) {
        const QPointF s = toScreen(m.lat, m.lon);
        if (s.x() < -40 || s.y() < -40 || s.x() > width() + 40 || s.y() > height() + 40) return;

        const double r = m.selected ? 13.0 : 10.0;

        // bayangan
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0, 0, 0, 45));
        p.drawEllipse(s + QPointF(1.5, 2.5), r, r * 0.9);

        if (m.selected) {
            p.setBrush(QColor(37, 99, 235, 60));
            p.drawEllipse(s, r + 9, r + 9);
        }

        p.setPen(QPen(Qt::white, 3));
        p.setBrush(m.color);
        p.drawEllipse(s, r, r);
        p.setPen(Qt::NoPen);
        p.setBrush(Qt::white);
        p.drawEllipse(s, 3.5, 3.5);

        if (!m.label.isEmpty()) {
            const int tw = fm.horizontalAdvance(m.label) + 12;
            const QRectF box(s.x() - tw / 2.0, s.y() - r - 26, tw, 20);
            p.setPen(Qt::NoPen);
            p.setBrush(m.selected ? QColor("#1d4ed8") : QColor(15, 23, 42, 220));
            p.drawRoundedRect(box, 6, 6);
            p.setPen(Qt::white);
            p.drawText(box, Qt::AlignCenter, m.label);
        }
    };

    for (const auto& m : std::as_const(m_markers))
        if (!m.selected) drawMarker(m);
    for (const auto& m : std::as_const(m_markers))
        if (m.selected) drawMarker(m);

    // --- pesan bila peta tidak bisa dimuat ---
    if (m_tiles.isEmpty() && !m_status.isEmpty()) {
        const QString ssl = QSslSocket::supportsSsl() ? "SSL/TLS: tersedia" : "SSL/TLS: TIDAK tersedia (Qt belum memuat plugin TLS)";
        const QString msg = "Peta tidak dapat dimuat\n" + m_status + "\n" + ssl +
                            "\nPeriksa koneksi internet / proxy / firewall. Mencoba lagi otomatis...";
        QFont f = font();
        f.setPointSize(9);
        p.setFont(f);
        const QRectF box(16, 16, qMin(width() - 32.0, 460.0), 96);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(255, 255, 255, 235));
        p.drawRoundedRect(box, 10, 10);
        p.setPen(QColor("#b91c1c"));
        p.drawText(box.adjusted(12, 8, -12, -8), Qt::AlignLeft | Qt::TextWordWrap, msg);
    }

    // --- atribusi (wajib untuk OpenStreetMap) ---
    QFont small = font();
    small.setPointSize(8);
    p.setFont(small);
    const QString attr = QString::fromUtf8(kServers[m_server % kServerCount].attr);
    const int aw = QFontMetrics(small).horizontalAdvance(attr) + 12;
    const QRectF abox(width() - aw - 6, height() - 24, aw, 18);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(255, 255, 255, 210));
    p.drawRoundedRect(abox, 4, 4);
    p.setPen(QColor("#334155"));
    p.drawText(abox, Qt::AlignCenter, attr);
}

void MapWidget::resizeEvent(QResizeEvent *)
{
    layoutButtons();
}

// ----------------------------------------------------------------- mouse ----

void MapWidget::mousePressEvent(QMouseEvent *e)
{
    if (e->button() != Qt::LeftButton) return;
    m_dragging = true;
    m_moved = false;
    m_pressPos = e->position().toPoint();
    m_lastPos = m_pressPos;
    setCursor(Qt::ClosedHandCursor);
}

void MapWidget::mouseMoveEvent(QMouseEvent *e)
{
    if (!m_dragging) return;
    const QPoint pos = e->position().toPoint();
    if ((pos - m_pressPos).manhattanLength() > 4) m_moved = true;

    const QPoint delta = pos - m_lastPos;
    m_lastPos = pos;

    const QPointF c = project(m_lat, m_lon, m_zoom) - QPointF(delta);
    const QPointF ll = unproject(c, m_zoom);
    m_lon = ll.x();
    m_lat = std::clamp(ll.y(), -85.0, 85.0);
    update();
}

void MapWidget::mouseReleaseEvent(QMouseEvent *e)
{
    if (e->button() != Qt::LeftButton) return;
    m_dragging = false;
    setCursor(Qt::OpenHandCursor);

    if (!m_moved) {
        const QPointF pos = e->position();
        for (int i = m_markers.size() - 1; i >= 0; --i) {
            const QPointF s = toScreen(m_markers[i].lat, m_markers[i].lon);
            if (QLineF(s, pos).length() <= 16.0) {
                emit markerClicked(m_markers[i].id);
                break;
            }
        }
    }
}

void MapWidget::mouseDoubleClickEvent(QMouseEvent *e)
{
    setZoom(m_zoom + 1, e->position());
}

void MapWidget::wheelEvent(QWheelEvent *e)
{
    const int dy = e->angleDelta().y();
    if (dy > 0)      setZoom(m_zoom + 1, e->position());
    else if (dy < 0) setZoom(m_zoom - 1, e->position());
    e->accept();
}
