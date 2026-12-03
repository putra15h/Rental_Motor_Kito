#include "database.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QCoreApplication>
#include <QSettings>
#include <QFile>
#include <QDebug>

static const char *kConnName = "rental_motor_kito";

Database& Database::instance()
{
    static Database inst;
    return inst;
}

Database::~Database()
{
    if (m_db.isValid() && m_db.isOpen())
        m_db.close();
}

QSqlDatabase& Database::db()
{
    return m_db;
}

QDateTime Database::clean(const QDateTime& dt)
{
    return dt.addMSecs(-dt.time().msec());
}

bool Database::tryConnect(const QString& driver, const QString& server,
                          const QString& database, bool windowsAuth,
                          const QString& user, const QString& password,
                          QString& error)
{
    m_db = QSqlDatabase();   // lepaskan referensi lama sebelum removeDatabase
    if (QSqlDatabase::contains(kConnName)) {
        {
            QSqlDatabase old = QSqlDatabase::database(kConnName, false);
            if (old.isOpen()) old.close();
        }
        QSqlDatabase::removeDatabase(kConnName);
    }

    QString conn = QString("DRIVER={%1};SERVER=%2;DATABASE=%3;")
                       .arg(driver, server, database);

    if (windowsAuth)
        conn += "Trusted_Connection=yes;";
    else
        conn += QString("UID=%1;PWD=%2;").arg(user, password);

    // ODBC Driver 18 mewajibkan enkripsi secara default; untuk server lokal
    // sertifikatnya self-signed sehingga harus dipercaya.
    if (driver.startsWith("ODBC Driver"))
        conn += "TrustServerCertificate=yes;";

    m_db = QSqlDatabase::addDatabase("QODBC", kConnName);
    m_db.setDatabaseName(conn);

    if (!m_db.open()) {
        error = m_db.lastError().text();
        return false;
    }
    return true;
}

bool Database::init()
{
    // ---- Baca / buat koneksi.ini ----
    const QString iniPath = QCoreApplication::applicationDirPath() + "/koneksi.ini";
    const bool iniBaru = !QFile::exists(iniPath);

    QSettings ini(iniPath, QSettings::IniFormat);
    if (iniBaru) {
        ini.setValue("Server", "localhost");               // nama komputer / IP server SQL
        ini.setValue("Instance", "SQLEXPRESS");            // nama instance; kosongkan jika instance default
        ini.setValue("Database", "RentalMotorKito");
        ini.setValue("WindowsAuth", true);                 // false = pakai User/Password SQL Server
        ini.setValue("User", "sa");
        ini.setValue("Password", "");
        ini.setValue("Driver", "");                        // kosong = deteksi otomatis
        ini.sync();
    }

    const QString host     = ini.value("Server", "localhost").toString().trimmed();
    const QString instance = ini.value("Instance", "SQLEXPRESS").toString().trimmed();
    const QString server   = instance.isEmpty() ? host : host + "\\" + instance;   // host\instance
    const QString database = ini.value("Database", "RentalMotorKito").toString();
    const bool windowsAuth = ini.value("WindowsAuth", true).toBool();
    const QString user     = ini.value("User", "sa").toString();
    const QString password = ini.value("Password", "").toString();
    const QString driverIni = ini.value("Driver", "").toString().trimmed();

    if (!QSqlDatabase::drivers().contains("QODBC")) {
        m_lastError = "Driver Qt 'QODBC' tidak ditemukan. Pastikan folder sqldrivers "
                      "(qsqlodbc.dll) ikut ter-deploy bersama aplikasi.";
        return false;
    }

    // ---- Coba beberapa driver ODBC SQL Server ----
    QStringList drivers;
    if (!driverIni.isEmpty()) drivers << driverIni;
    drivers << "ODBC Driver 18 for SQL Server"
            << "ODBC Driver 17 for SQL Server"
            << "SQL Server";

    QString errors;
    for (const QString& drv : std::as_const(drivers)) {
        QString err;
        if (tryConnect(drv, server, database, windowsAuth, user, password, err)) {
            // Pastikan script SQL sudah dijalankan di SSMS
            QSqlQuery q(m_db);
            if (!q.exec("SELECT TOP 1 id FROM motor")) {
                m_lastError = "Terhubung ke database '" + database + "', tetapi tabel belum ada.\n"
                              "Jalankan script database/RentalMotorKito.sql di SSMS terlebih dahulu.\n\n"
                              + q.lastError().text();
                return false;
            }
            q.finish();

            // Migrasi otomatis: kolom foto motor (untuk database lama yang dibuat sebelum fitur foto)
            QSqlQuery mig(m_db);
            if (!mig.exec("IF COL_LENGTH('dbo.motor','gambar') IS NULL "
                          "ALTER TABLE dbo.motor ADD gambar VARBINARY(MAX) NULL"))
                qWarning() << "Gagal menambah kolom gambar:" << mig.lastError().text();
            return true;
        }
        errors += "• " + drv + ":\n  " + err.left(300) + "\n";
    }

    m_lastError = "Tidak dapat terhubung ke SQL Server.\n\n"
                  "Server   : " + server + "\n"
                  "Database : " + database + "\n"
                  "Login    : " + (windowsAuth ? QString("Windows Authentication") : user) + "\n\n"
                  "Periksa file koneksi.ini di folder aplikasi:\n" + iniPath + "\n\n"
                  "Detail:\n" + errors;
    return false;
}
