#pragma once
#include <QWidget>
#include <QList>

class DashboardPage : public QWidget {
    Q_OBJECT
public:
    explicit DashboardPage(QWidget* parent = nullptr);
    void setAdmin(bool admin);

signals:
    void goStock();
    void goPlanning();
    void openStockAdmin();
    void openAddEvent();
    void importPdf();

private:
    QList<QWidget*> m_adminCards;
};
