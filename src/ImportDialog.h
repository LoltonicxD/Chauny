#pragma once
#include <QDialog>
#include "ScheduleParser.h"

class DataStore;
class QTableWidget;
class QCheckBox;
class QPushButton;
class QLabel;

// Aperçu des événements lus dans un PDF d'emploi du temps, avant de les ajouter au calendrier.
class ImportDialog : public QDialog {
    Q_OBJECT
public:
    ImportDialog(DataStore* store, const QString& pdfPath, const QList<ParsedEvent>& events, const QString& rawText,
                 QWidget* parent = nullptr);
    int importedCount() const { return m_imported; }

private:
    void addRow(const ParsedEvent& e, bool checked, const QString& remark);
    void setAllChecked(bool on);
    void updateImportButton();
    void showRawText();
    void doImport();

    DataStore* m_store;
    QString m_pdfPath;
    QString m_rawText;
    QTableWidget* m_table = nullptr;
    QCheckBox* m_attach = nullptr;
    QPushButton* m_import = nullptr;
    QLabel* m_summary = nullptr;
    int m_imported = 0;
};
