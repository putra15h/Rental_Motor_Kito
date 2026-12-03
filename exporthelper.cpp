#include "exporthelper.h"
#include "database.h"

#include <QFileDialog>
#include <QMessageBox>
#include <QSqlQuery>
#include <QSqlRecord>
#include <QFile>
#include <QTextStream>
#include <QDateTime>
#include <QStandardPaths>
#include <QSqlError>
#include <QStringConverter>

static QString csvCell(const QString &s)
{
    QString v = s;
    v.replace('"', "\"\"");
    return '"' + v + '"';
}

bool ExportHelper::exportQueryToCsv(QWidget *parent, const QString &sql, const QString &defaultName)
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    const QString name = QString("%1_%2.csv").arg(defaultName, QDateTime::currentDateTime().toString("yyyyMMdd_HHmm"));
    const QString path = QFileDialog::getSaveFileName(parent, "Simpan CSV", dir + "/" + name, "CSV (*.csv)");
    if (path.isEmpty()) return false;

    QSqlQuery q(Database::instance().db());
    if (!q.exec(sql)) {
        QMessageBox::critical(parent, "Ekspor Gagal", q.lastError().text());
        return false;
    }

    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::critical(parent, "Ekspor Gagal", "Tidak dapat menulis file:\n" + path);
        return false;
    }
    QTextStream out(&f);
    out.setEncoding(QStringConverter::Utf8);
    out.setGenerateByteOrderMark(true);          // agar Excel membaca UTF-8 dengan benar

    const QSqlRecord rec = q.record();
    QStringList head;
    for (int i = 0; i < rec.count(); ++i) head << csvCell(rec.fieldName(i));
    out << head.join(';') << "\r\n";

    int rows = 0;
    while (q.next()) {
        QStringList cells;
        for (int i = 0; i < rec.count(); ++i) {
            const QVariant v = q.value(i);
            if (v.typeId() == QMetaType::QByteArray) cells << "";          // lewati kolom foto
            else if (v.typeId() == QMetaType::QDateTime) cells << csvCell(v.toDateTime().toString("yyyy-MM-dd HH:mm"));
            else cells << csvCell(v.toString());
        }
        out << cells.join(';') << "\r\n";
        ++rows;
    }
    f.close();
    QMessageBox::information(parent, "Berhasil", QString("%1 baris diekspor ke:\n%2").arg(rows).arg(path));
    return true;
}
