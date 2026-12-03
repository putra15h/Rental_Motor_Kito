#include "logindialog.h"
#include "database.h"

#include <QVBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QPixmap>
#include <QIcon>
#include <QSqlQuery>
#include <QCryptographicHash>
#include <QInputDialog>
#include <QMessageBox>

QString LoginDialog::hash(const QString &username, const QString &password)
{
    const QByteArray data = ("kito$" + username.toLower() + "$" + password).toUtf8();
    return QString::fromLatin1(QCryptographicHash::hash(data, QCryptographicHash::Sha256).toHex());
}

bool LoginDialog::ensureTable()
{
    QSqlQuery q(Database::instance().db());
    if (!q.exec("IF OBJECT_ID(N'dbo.admin', N'U') IS NULL "
                "CREATE TABLE dbo.admin ("
                " id INT IDENTITY(1,1) NOT NULL PRIMARY KEY,"
                " username NVARCHAR(50) NOT NULL UNIQUE,"
                " password_hash NVARCHAR(64) NOT NULL,"
                " nama NVARCHAR(100) NULL)"))
        return false;
    q.finish();

    QSqlQuery c(Database::instance().db());
    c.exec("SELECT COUNT(*) FROM dbo.admin");
    if (c.next() && c.value(0).toInt() == 0) {
        QSqlQuery ins(Database::instance().db());
        ins.prepare("INSERT INTO dbo.admin (username, password_hash, nama) VALUES (?, ?, ?)");
        ins.addBindValue("admin");
        ins.addBindValue(hash("admin", "admin123"));
        ins.addBindValue("Administrator");
        return ins.exec();
    }
    return true;
}

bool LoginDialog::verify(const QString &username, const QString &password)
{
    QSqlQuery q(Database::instance().db());
    q.prepare("SELECT COUNT(*) FROM dbo.admin WHERE username = ? AND password_hash = ?");
    q.addBindValue(username.trimmed());
    q.addBindValue(hash(username.trimmed(), password));
    return q.exec() && q.next() && q.value(0).toInt() > 0;
}

bool LoginDialog::changePassword(QWidget *parent, const QString &username)
{
    bool ok = false;
    const QString old = QInputDialog::getText(parent, "Ganti Password", "Password lama:",
                                              QLineEdit::Password, QString(), &ok);
    if (!ok) return false;
    if (!verify(username, old)) {
        QMessageBox::warning(parent, "Ganti Password", "Password lama salah.");
        return false;
    }
    const QString p1 = QInputDialog::getText(parent, "Ganti Password", "Password baru (min. 6 karakter):",
                                             QLineEdit::Password, QString(), &ok);
    if (!ok) return false;
    if (p1.length() < 6) {
        QMessageBox::warning(parent, "Ganti Password", "Password minimal 6 karakter.");
        return false;
    }
    const QString p2 = QInputDialog::getText(parent, "Ganti Password", "Ulangi password baru:",
                                             QLineEdit::Password, QString(), &ok);
    if (!ok) return false;
    if (p1 != p2) {
        QMessageBox::warning(parent, "Ganti Password", "Konfirmasi password tidak sama.");
        return false;
    }
    QSqlQuery q(Database::instance().db());
    q.prepare("UPDATE dbo.admin SET password_hash = ? WHERE username = ?");
    q.addBindValue(hash(username, p1));
    q.addBindValue(username);
    if (!q.exec()) {
        QMessageBox::critical(parent, "Ganti Password", "Gagal menyimpan password baru.");
        return false;
    }
    QMessageBox::information(parent, "Berhasil", "Password berhasil diganti.");
    return true;
}

LoginDialog::LoginDialog(QWidget *parent) : QDialog(parent)
{
    setWindowTitle("Login - Kito Rental Motor");
    setWindowIcon(QIcon(":/resources/logo.png"));
    setFixedSize(360, 430);
    setStyleSheet("QDialog { background: #0f172a; } QLabel { color: #e2e8f0; background: transparent; }");

    auto *lay = new QVBoxLayout(this);
    lay->setContentsMargins(32, 28, 32, 28);
    lay->setSpacing(10);

    QPixmap logo(":/resources/logo.png");
    auto *img = new QLabel;
    img->setPixmap(logo.scaled(84, 84, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    img->setAlignment(Qt::AlignCenter);
    lay->addWidget(img);

    auto *title = new QLabel("KITO RENTAL MOTOR");
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet("color: white; font-size: 18px; font-weight: 800; letter-spacing: 2px;");
    lay->addWidget(title);

    auto *sub = new QLabel("Silakan masuk sebagai admin");
    sub->setAlignment(Qt::AlignCenter);
    sub->setStyleSheet("color: #94a3b8; font-size: 12px; margin-bottom: 10px;");
    lay->addWidget(sub);

    m_edUser = new QLineEdit;
    m_edUser->setPlaceholderText("Username");
    m_edUser->setMinimumHeight(38);
    lay->addWidget(m_edUser);

    m_edPass = new QLineEdit;
    m_edPass->setPlaceholderText("Password");
    m_edPass->setEchoMode(QLineEdit::Password);
    m_edPass->setMinimumHeight(38);
    lay->addWidget(m_edPass);

    m_lblError = new QLabel;
    m_lblError->setAlignment(Qt::AlignCenter);
    m_lblError->setStyleSheet("color: #f87171; font-size: 12px;");
    lay->addWidget(m_lblError);

    auto *btn = new QPushButton("Masuk");
    btn->setMinimumHeight(42);
    btn->setCursor(Qt::PointingHandCursor);
    btn->setDefault(true);
    btn->setStyleSheet("QPushButton { background: qlineargradient(x1:0,y1:0,x2:1,y2:0, stop:0 #2563eb, stop:1 #7c3aed);"
                       " color: white; border: none; border-radius: 10px; font-size: 14px; font-weight: 700; }"
                       "QPushButton:hover { background: #1d4ed8; }");
    lay->addWidget(btn);
    lay->addStretch();

    connect(btn, &QPushButton::clicked, this, &LoginDialog::onLogin);
    connect(m_edPass, &QLineEdit::returnPressed, this, &LoginDialog::onLogin);
    connect(m_edUser, &QLineEdit::returnPressed, m_edPass, qOverload<>(&QWidget::setFocus));
}

void LoginDialog::onLogin()
{
    const QString u = m_edUser->text().trimmed();
    if (u.isEmpty() || m_edPass->text().isEmpty()) {
        m_lblError->setText("Username dan password wajib diisi.");
        return;
    }
    if (verify(u, m_edPass->text())) {
        m_username = u;
        accept();
        return;
    }
    ++m_attempts;
    m_edPass->clear();
    if (m_attempts >= 3) {
        QMessageBox::critical(this, "Login Gagal", "Gagal login 3 kali. Aplikasi ditutup.");
        reject();
        return;
    }
    m_lblError->setText(QString("Username atau password salah (%1/3).").arg(m_attempts));
}
