#pragma once
#include <QWidget>
#include <QList>

class DataStore;
class QScrollArea;
class QGridLayout;
class QPushButton;
class QLabel;
class QComboBox;

// Planning saison 2026 / 2027 (septembre 2026 -> juillet 2027)
// Les PDF peuvent être joints aux événements (bouton dans la fiche événement,
// ou glisser-déposer un PDF depuis l'explorateur sur un jour / un événement).
class PlanningPage : public QWidget {
    Q_OBJECT
public:
    PlanningPage(DataStore* store, QWidget* parent = nullptr);
    void setAdmin(bool admin);

public slots:
    void rebuild();

signals:
    void newEventRequested(const QString& date, const QStringList& pdfs);
    void eventOpened(const QString& eventId);
    void importPdfRequested();

protected:
    void resizeEvent(QResizeEvent* e) override;

private:
    void relayoutMonths();

    DataStore* m_store;
    QScrollArea* m_scroll;
    QWidget* m_content;
    QGridLayout* m_grid;
    QPushButton* m_addBtn;
    QPushButton* m_importBtn;
    QLabel* m_hint;
    QComboBox* m_jump;
    QList<QWidget*> m_months;
    int m_columns = 0;
    bool m_admin = false;
};
