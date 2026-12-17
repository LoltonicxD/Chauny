#pragma once
#include <QMainWindow>
#include "LoginDialog.h"

class DataStore;
class QStackedWidget;
class QPushButton;
class QLabel;
class DashboardPage;
class StockPage;
class PlanningPage;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(DataStore* store, QWidget* parent = nullptr);
    void setSession(const UserSession& session);
    void navigate(int page);

signals:
    void logoutRequested();

private:
    void openStockDialog(const QString& ref = {});
    void openNewEvent(const QString& date, const QStringList& pdfs);
    void openEvent(const QString& id);
    void importPdf();

    DataStore* m_store;
    UserSession m_session;
    QStackedWidget* m_stack;
    QPushButton* m_nav[3];
    QLabel* m_statusDot;
    QLabel* m_statusText;
    QLabel* m_roleBadge;
    DashboardPage* m_dashboard;
    StockPage* m_stock;
    PlanningPage* m_planning;
};
