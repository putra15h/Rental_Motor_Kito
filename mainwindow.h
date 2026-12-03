#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

class QStackedWidget;
class QPushButton;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(const QString &user = QString(), QWidget *parent = nullptr);

signals:
    void dataChanged();

private:
    void setupUi();
    void setupMenu();
    QString m_user;
    QPushButton* createNavButton(const QString& text, const QString& icon);

    QStackedWidget *m_stack = nullptr;
    QList<QPushButton*> m_navButtons;
};

#endif // MAINWINDOW_H
