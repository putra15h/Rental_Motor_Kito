#ifndef PENGEMBALIANWIDGET_H
#define PENGEMBALIANWIDGET_H

#include <QWidget>

class QTableWidget;
class QLineEdit;

class PengembalianWidget : public QWidget
{
    Q_OBJECT
public:
    explicit PengembalianWidget(QWidget *parent = nullptr);
    void refresh();

private slots:
    void onKembalikan();
    void onLihatNota();

private:
    void setupUi();
    void loadData();

    QTableWidget *m_table = nullptr;
    QLineEdit *m_search = nullptr;
};

#endif // PENGEMBALIANWIDGET_H