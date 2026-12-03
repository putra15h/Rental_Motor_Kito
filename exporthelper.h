#ifndef EXPORTHELPER_H
#define EXPORTHELPER_H

#include <QString>
class QWidget;

/*
 * FITUR TAMBAHAN #2: Ekspor data ke CSV (bisa dibuka di Excel).
 * Menu: Alat > Ekspor Data Motor / Ekspor Data Penyewaan.
 */
namespace ExportHelper {
    bool exportQueryToCsv(QWidget *parent, const QString &sql, const QString &defaultName);
}

#endif // EXPORTHELPER_H
