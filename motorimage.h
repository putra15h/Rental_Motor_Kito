#ifndef MOTORIMAGE_H
#define MOTORIMAGE_H

#include "database.h"

#include <QPixmap>
#include <QImage>
#include <QHash>
#include <QByteArray>
#include <QBuffer>
#include <QPainter>
#include <QPainterPath>
#include <QLinearGradient>
#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
#include <QMetaType>
#include <QDir>
#include <QImageReader>
#include <QStringList>
#include <QFileInfo>
#include <QList>
#include <QPair>

// Foto motor disimpan di database (kolom motor.gambar, VARBINARY(MAX)),
// sehingga ikut ter-backup bersama database dan tidak bergantung pada file di komputer.
namespace MotorImage {

inline QHash<int, QPixmap>& cache()
{
    static QHash<int, QPixmap> c;
    return c;
}

// Baca file gambar -> kecilkan (maks 800x500) -> bytes JPEG. Kosong jika gagal dibaca.
inline QByteArray encodeFromFile(const QString& path, QString* error = nullptr)
{
    QImageReader reader(path);
    reader.setAutoDetectImageFormat(true);   // deteksi dari isi file, bukan dari ekstensi
    reader.setAutoTransform(true);           // hormati rotasi EXIF (foto HP)
    QImage img = reader.read();
    if (img.isNull()) {
        if (error) {
            QStringList fmts;
            for (const QByteArray& f : QImageReader::supportedImageFormats()) fmts << QString::fromLatin1(f);
            *error = QString("%1\n\nFormat yang didukung di komputer ini: %2")
                         .arg(reader.errorString(), fmts.join(", "));
        }
        return {};
    }
    if (img.width() > 800 || img.height() > 500)
        img = img.scaled(800, 500, Qt::KeepAspectRatio, Qt::SmoothTransformation);

    // JPEG tidak punya transparansi -> letakkan di atas latar putih
    QImage flat(img.size(), QImage::Format_RGB32);
    flat.fill(Qt::white);
    {
        QPainter p(&flat);
        p.drawImage(0, 0, img);
    }

    QByteArray bytes;
    QBuffer buf(&bytes);
    buf.open(QIODevice::WriteOnly);
    if (!flat.save(&buf, "JPG", 85)) {          // cadangan bila plugin JPEG tidak ada
        bytes.clear();
        buf.close();
        buf.setBuffer(&bytes);
        buf.open(QIODevice::WriteOnly);
        flat.save(&buf, "PNG");
    }
    return bytes;
}

// Ambil foto motor dari database (hasil di-cache). Pixmap kosong = belum ada foto.
inline QPixmap load(int motorId)
{
    auto& c = cache();
    if (c.contains(motorId)) return c.value(motorId);

    QPixmap pm;
    QSqlQuery q(Database::instance().db());
    q.prepare("SELECT gambar FROM motor WHERE id=?");
    q.addBindValue(motorId);
    if (q.exec() && q.next()) {
        const QByteArray b = q.value(0).toByteArray();
        if (!b.isEmpty()) pm.loadFromData(b);
    }
    q.finish();
    c.insert(motorId, pm);
    return pm;
}

inline void invalidate(int motorId) { cache().remove(motorId); }

// Simpan foto; bytes kosong = hapus foto (NULL).
inline bool save(int motorId, const QByteArray& bytes, QString* error = nullptr)
{
    QSqlQuery q(Database::instance().db());
    q.prepare("UPDATE motor SET gambar=? WHERE id=?");
    q.addBindValue(bytes.isEmpty() ? QVariant(QMetaType::fromType<QByteArray>())
                                   : QVariant(bytes));
    q.addBindValue(motorId);
    const bool ok = q.exec();
    if (!ok && error) *error = q.lastError().text();
    invalidate(motorId);
    return ok;
}

// Gambar pengganti bila motor belum punya foto
inline QPixmap placeholder(const QSize& s)
{
    QPixmap pm(s);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    QLinearGradient g(0, 0, s.width(), s.height());
    g.setColorAt(0, QColor("#e0e7ff"));
    g.setColorAt(1, QColor("#f3e8ff"));
    p.setBrush(g);
    p.setPen(Qt::NoPen);
    p.drawRoundedRect(QRectF(QPointF(0, 0), QSizeF(s)), 8, 8);
    // Lingkaran dekoratif lembut
    p.setClipRect(QRectF(QPointF(0, 0), QSizeF(s)));
    p.setBrush(QColor(255, 255, 255, 90));
    p.drawEllipse(QPointF(s.width() * 0.88, s.height() * 0.15), s.height() * 0.45, s.height() * 0.45);
    p.setBrush(QColor(99, 102, 241, 28));
    p.drawEllipse(QPointF(s.width() * 0.08, s.height() * 0.95), s.height() * 0.5, s.height() * 0.5);

    const bool big = s.height() >= 120;
    // Ikon motor (gambar, bukan emoji)
    const QPixmap ic(QStringLiteral(":/resources/motor_icon_color.png"));
    const QPixmap icS = ic.scaled(QSize(int(s.width() * 0.55), int(s.height() * (big ? 0.46 : 0.55))),
                                  Qt::KeepAspectRatio, Qt::SmoothTransformation);
    const int iy = big ? int(s.height() * 0.17) : (s.height() - icS.height()) / 2;
    p.drawPixmap((s.width() - icS.width()) / 2, iy, icS);

    if (big) {
        p.setPen(QColor("#4f46e5"));
        QFont f = p.font();
        f.setPixelSize(15);
        f.setBold(true);
        p.setFont(f);
        p.drawText(QRect(0, int(s.height() * 0.66), s.width(), 24), Qt::AlignCenter, "Belum ada foto");
        f.setPixelSize(11);
        f.setBold(false);
        p.setFont(f);
        p.setPen(QColor("#6366f1"));
        p.drawText(QRect(0, int(s.height() * 0.66) + 24, s.width(), 20), Qt::AlignCenter,
                   "Klik \"Pilih Foto\" untuk menambahkan");

        // Bingkai putus-putus
        QPen pen(QColor("#a5b4fc"), 2, Qt::DashLine);
        p.setPen(pen);
        p.setBrush(Qt::NoBrush);
        p.drawRoundedRect(QRectF(3, 3, s.width() - 6, s.height() - 6), 12, 12);
    }
    return pm;
}

// Skala + potong tengah (seragam) dengan sudut membulat; placeholder jika src kosong
inline QPixmap cover(const QPixmap& src, const QSize& s, int radius = 8)
{
    if (src.isNull()) return placeholder(s);
    const QPixmap scaled = src.scaled(s, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
    QPixmap out(s);
    out.fill(Qt::transparent);
    QPainter p(&out);
    p.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    QPainterPath path;
    path.addRoundedRect(QRectF(QPointF(0, 0), QSizeF(s)), radius, radius);
    p.setClipPath(path);
    p.drawPixmap((s.width() - scaled.width()) / 2, (s.height() - scaled.height()) / 2, scaled);
    return out;
}

// Isi otomatis foto motor yang masih kosong dari folder (mis. <folder exe>/foto_motor).
// Nama file dicocokkan dengan nama motor: "beat.jpg" / "honda_beat.png" -> "Honda Beat".
// Mengembalikan jumlah motor yang berhasil diberi foto.
inline int seedFromFolder(const QString& dirPath)
{
    QDir dir(dirPath);
    if (!dir.exists()) return 0;
    const QFileInfoList files = dir.entryInfoList(
        {"*.jpg", "*.jpeg", "*.png", "*.webp"}, QDir::Files);
    if (files.isEmpty()) return 0;

    auto norm = [](QString t) {
        t = t.toLower();
        QString o;
        for (const QChar c : t) if (c.isLetterOrNumber()) o += c;
        return o;
    };

    QList<QPair<int, QString>> rows;
    {
        QSqlQuery q(Database::instance().db());
        if (!q.exec("SELECT id, nama FROM motor WHERE gambar IS NULL")) return 0;
        while (q.next()) rows.append({q.value(0).toInt(), q.value(1).toString()});
        q.finish();
    }

    int count = 0;
    for (const auto& r : rows) {
        const QString nama = norm(r.second);
        QFileInfo best;
        int bestLen = 0;
        for (const QFileInfo& fi : files) {
            const QString key = norm(fi.completeBaseName());
            if (key.size() > bestLen && nama.contains(key)) { best = fi; bestLen = key.size(); }
        }
        if (bestLen == 0) continue;
        const QByteArray bytes = encodeFromFile(best.absoluteFilePath());
        if (!bytes.isEmpty() && save(r.first, bytes)) ++count;
    }
    return count;
}

} // namespace MotorImage

#endif // MOTORIMAGE_H
