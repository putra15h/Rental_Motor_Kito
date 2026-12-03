#ifndef DATABASE_H
#define DATABASE_H

#include <QSqlDatabase>
#include <QString>
#include <QDateTime>

/*
 * Koneksi ke Microsoft SQL Server (database dibuat lewat SSMS memakai
 * script database/RentalMotorKito.sql).
 *
 * Pengaturan koneksi dibaca dari file "koneksi.ini" yang berada di folder
 * yang sama dengan RentalMotor.exe. File ini dibuat otomatis saat pertama
 * kali aplikasi dijalankan.
 */
class Database
{
public:
    static Database& instance();

    bool init();                       // true jika terhubung
    QSqlDatabase& db();
    QString lastError() const { return m_lastError; }

    // Hilangkan milidetik agar aman di-bind ke kolom DATETIME2(0) via ODBC
    static QDateTime clean(const QDateTime& dt);

private:
    Database() = default;
    ~Database();
    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    bool tryConnect(const QString& driver, const QString& server,
                    const QString& database, bool windowsAuth,
                    const QString& user, const QString& password,
                    QString& error);

    QSqlDatabase m_db;
    QString m_lastError;
};

#endif // DATABASE_H
