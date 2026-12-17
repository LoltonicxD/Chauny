#pragma once
#include <QDialog>

class DataStore;
class QComboBox;
class QSpinBox;
class QLabel;

// Modale admin : gestion des quantités PC 1 kW / PC 2 kW / Rouleau / Découpe
class StockDialog : public QDialog {
    Q_OBJECT
public:
    StockDialog(DataStore* store, const QString& ref, QWidget* parent = nullptr);

private:
    void loadGel(const QString& ref);
    void onStatusChanged();
    void onQtyChanged();
    void updateRecap();
    void save();

    DataStore* m_store;
    QComboBox* m_gel;
    QLabel* m_swatch;
    QLabel* m_gelTitle;
    QLabel* m_gelInfo;
    QComboBox* m_status;
    QSpinBox* m_pc1;
    QSpinBox* m_pc2;
    QSpinBox* m_rouleau;
    QSpinBox* m_decoupe;
    QLabel* m_recap;
    bool m_loading = false;
};
