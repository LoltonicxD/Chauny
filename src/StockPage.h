#pragma once
#include <QWidget>

class DataStore;
class QLineEdit;
class QLabel;
class QListWidget;
class QButtonGroup;
class QPushButton;

// Catalogue & disponibilités LEE Filters
class StockPage : public QWidget {
    Q_OBJECT
public:
    StockPage(DataStore* store, QWidget* parent = nullptr);
    void setAdmin(bool admin);

public slots:
    void refresh();

signals:
    void editGel(const QString& ref);
    void openStockAdmin();

private:
    DataStore* m_store;
    QLineEdit* m_search;
    QLabel* m_count;
    QListWidget* m_list;
    QButtonGroup* m_filters;
    QPushButton* m_adminBtn;
    QString m_filter = "all";
    bool m_admin = false;
};
