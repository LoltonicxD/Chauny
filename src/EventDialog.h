#pragma once
#include <QDialog>

class DataStore;
class QLineEdit;
class QDateEdit;
class QComboBox;
class QCheckBox;
class QListWidget;
class QPushButton;
class QLabel;

// Fiche événement : création / modification / consultation, avec gestion des PDF joints.
class EventDialog : public QDialog {
    Q_OBJECT
public:
    // Nouvel événement à la date donnée (pdfs = fichiers à joindre d'emblée, ex. glisser-déposer)
    EventDialog(DataStore* store, const QString& date, const QStringList& pdfs, QWidget* parent = nullptr);
    // Événement existant (lecture seule si readOnly)
    EventDialog(DataStore* store, const QString& eventId, bool readOnly, QWidget* parent = nullptr);

protected:
    void dragEnterEvent(QDragEnterEvent* e) override;
    void dropEvent(QDropEvent* e) override;

private:
    void build();
    void addPdfFiles(const QStringList& paths);
    void browsePdf();
    void openSelectedPdf();
    void removeSelectedPdf();
    void updatePdfButtons();
    void save();
    void remove();

    DataStore* m_store;
    QString m_eventId;    // vide = création
    bool m_readOnly = false;
    QStringList m_removed; // PDF déjà stockés à détacher à l'enregistrement

    QLabel* m_heading = nullptr;
    QLineEdit* m_title = nullptr;
    QDateEdit* m_start = nullptr;
    QCheckBox* m_multi = nullptr;
    QDateEdit* m_end = nullptr;
    QComboBox* m_type = nullptr;
    QListWidget* m_pdfs = nullptr;
    QPushButton* m_addPdf = nullptr;
    QPushButton* m_openPdf = nullptr;
    QPushButton* m_removePdf = nullptr;
    QPushButton* m_delete = nullptr;
    QPushButton* m_save = nullptr;
    QLabel* m_dropHint = nullptr;
};
