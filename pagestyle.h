#ifndef PAGESTYLE_H
#define PAGESTYLE_H

#include <QFrame>
#include <QLabel>
#include <QPixmap>
#include <QGraphicsDropShadowEffect>
#include <QColor>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QString>

// Gaya visual bersama supaya setiap halaman berwarna (tidak polos)
namespace PageStyle {

// Banner judul dengan latar gradien + ikon bulat di kanan
// compact = true -> banner lebih pendek (dipakai di halaman berisi tabel agar ruang tabel lebih luas)
inline QFrame* banner(const QString& icon, const QString& title, const QString& subtitle,
                      const QString& c1, const QString& c2, bool compact = false)
{
    const int minH    = compact ? 64 : 100;
    const int marginV = compact ? 10 : 18;
    const int titlePx = compact ? 20 : 26;
    const int subPx   = compact ? 12 : 13;
    const int iconSz  = compact ? 44 : 64;

    auto *f = new QFrame;
    f->setObjectName("pageBanner");
    f->setStyleSheet(QString("#pageBanner { background: qlineargradient(x1:0,y1:0,x2:1,y2:0, "
                             "stop:0 %1, stop:1 %2); border-radius: 18px; border: none; }").arg(c1, c2));
    f->setMinimumHeight(minH);

    auto *h = new QHBoxLayout(f);
    h->setContentsMargins(24, marginV, 24, marginV);
    h->setSpacing(16);

    auto *col = new QVBoxLayout;
    col->setSpacing(compact ? 2 : 4);

    auto *lblTitle = new QLabel(title);
    lblTitle->setStyleSheet(QString("color: white; font-size: %1px; font-weight: 800; "
                                    "background: transparent; border: none;").arg(titlePx));
    auto *lblSub = new QLabel(subtitle);
    lblSub->setWordWrap(true);
    lblSub->setStyleSheet(QString("color: rgba(255,255,255,0.88); font-size: %1px; "
                                  "background: transparent; border: none;").arg(subPx));
    col->addStretch();
    col->addWidget(lblTitle);
    col->addWidget(lblSub);
    col->addStretch();

    auto *lblIcon = new QLabel;
    if (icon.startsWith(":/"))
        lblIcon->setPixmap(QPixmap(icon).scaledToWidth(int(iconSz * 0.62), Qt::SmoothTransformation));
    else
        lblIcon->setText(icon);
    lblIcon->setFixedSize(iconSz, iconSz);
    lblIcon->setAlignment(Qt::AlignCenter);
    lblIcon->setStyleSheet(QString("font-size: %1px; background: rgba(255,255,255,0.22); "
                                   "border-radius: %2px; border: none;")
                               .arg(compact ? 22 : 30).arg(iconSz / 2));

    h->addLayout(col, 1);
    h->addWidget(lblIcon);
    return f;
}

// Gaya tabel: header berwarna, baris selang-seling bernuansa, seleksi berwarna
inline QString tableStyle(const QString& headBg, const QString& headFg,
                          const QString& altRow, const QString& selBg)
{
    return QString(R"(
        QTableWidget { background: white; alternate-background-color: %3;
            border: 1px solid #e2e8f0; border-radius: 12px; gridline-color: transparent;
            font-size: 13px; }
        QHeaderView::section { background: %1; color: %2; padding: 12px; border: none;
            font-weight: 700; font-size: 12px; }
        QTableWidget::item { padding: 8px; border-bottom: 1px solid #f1f5f9; }
        QTableWidget::item:selected { background: %4; color: #0f172a; }
    )").arg(headBg, headFg, altRow, selBg);
}

// Judul bagian dengan garis warna di kiri
inline QString sectionTitle(const QString& color)
{
    return QString("font-size: 15px; font-weight: bold; color: #0f172a; "
                   "border: none; border-left: 5px solid %1; padding-left: 10px;").arg(color);
}

// Bayangan lembut di bawah kartu (kesan "mengambang")
inline void softShadow(QWidget *w, int blur = 28, int alpha = 30)
{
    auto *sh = new QGraphicsDropShadowEffect(w);
    sh->setBlurRadius(blur);
    sh->setOffset(0, 4);
    sh->setColor(QColor(15, 23, 42, alpha));
    w->setGraphicsEffect(sh);
}

} // namespace PageStyle

#endif // PAGESTYLE_H
