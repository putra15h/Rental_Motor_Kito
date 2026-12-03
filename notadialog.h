#ifndef NOTADIALOG_H
#define NOTADIALOG_H

#include <QDialog>

class NotaDialog : public QDialog
{
    Q_OBJECT
public:
    explicit NotaDialog(int penyewaanId, QWidget *parent = nullptr);

private:
    QString buildNotaHtml(int id);
    void onCetak();

    int m_id;
};

#endif // NOTADIALOG_H