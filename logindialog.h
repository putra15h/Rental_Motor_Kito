#ifndef LOGINDIALOG_H
#define LOGINDIALOG_H

#include <QDialog>
#include <QString>

class QLineEdit;
class QLabel;

/*
 * FITUR TAMBAHAN #1: Login admin + Ganti Password.
 * Akun disimpan di tabel `admin` (dibuat otomatis). Password disimpan sebagai
 * hash SHA-256 (bukan teks biasa).
 * Akun bawaan: username "admin", password "admin123" (segera ganti lewat menu Akun).
 */
class LoginDialog : public QDialog
{
    Q_OBJECT
public:
    explicit LoginDialog(QWidget *parent = nullptr);

    QString username() const { return m_username; }

    static bool ensureTable();                         // buat tabel + akun bawaan
    static bool changePassword(QWidget *parent, const QString &username);

private slots:
    void onLogin();

private:
    static QString hash(const QString &username, const QString &password);
    static bool verify(const QString &username, const QString &password);

    QLineEdit *m_edUser = nullptr;
    QLineEdit *m_edPass = nullptr;
    QLabel *m_lblError = nullptr;
    QString m_username;
    int m_attempts = 0;
};

#endif // LOGINDIALOG_H
