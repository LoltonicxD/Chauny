#include "ImportDialog.h"
#include "DataStore.h"
#include "Theme.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QSet>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

namespace {
enum Col { ColCheck, ColDate, ColTitle, ColType, ColRemark };
const QDate kSeasonStart(2026, 9, 1);
const QDate kSeasonEnd(2027, 7, 31);
const QStringList kTypes = {"spectacle", "scolaire", "residence", "location", "maintenance"};
}

ImportDialog::ImportDialog(DataStore* store, const QString& pdfPath, const QList<ParsedEvent>& events,
                           const QString& rawText, QWidget* parent)
    : QDialog(parent)
    , m_store(store)
    , m_pdfPath(pdfPath)
    , m_rawText(rawText)
{
    setWindowTitle("📥 Importer un emploi du temps PDF");
    resize(980, 640);
    auto* layout = new QVBoxLayout(this);

    auto* title = new QLabel("📥 Emploi du temps lu dans « " + QFileInfo(pdfPath).fileName() + " »");
    title->setStyleSheet("font-size: 14pt; font-weight: 800;");
    layout->addWidget(title);
    m_summary = new QLabel;
    m_summary->setWordWrap(true);
    m_summary->setStyleSheet("color:#95a5a6;");
    layout->addWidget(m_summary);

    m_table = new QTableWidget(0, 5);
    m_table->setHorizontalHeaderLabels({"", "Date", "Nom de l'événement", "Catégorie", "Remarque"});
    m_table->horizontalHeader()->setSectionResizeMode(ColCheck, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(ColDate, QHeaderView::Fixed);
    m_table->horizontalHeader()->setSectionResizeMode(ColTitle, QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(ColType, QHeaderView::Fixed);
    m_table->horizontalHeader()->setSectionResizeMode(ColRemark, QHeaderView::Interactive);
    m_table->setColumnWidth(ColDate, 190);
    m_table->setColumnWidth(ColType, 190);
    m_table->setColumnWidth(ColRemark, 200);
    m_table->verticalHeader()->setVisible(false);
    m_table->verticalHeader()->setDefaultSectionSize(38);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setStyleSheet("QTableWidget { background:#1c1c1c; gridline-color:#2f2f2f; border:1px solid #333; border-radius:8px; }"
                           "QHeaderView::section { background:#242424; color:#95a5a6; border:none; padding:6px; font-weight:bold; }");
    layout->addWidget(m_table, 1);
    connect(m_table, &QTableWidget::itemChanged, this, &ImportDialog::updateImportButton);

    // Événements trouvés
    QSet<QString> existing;
    for (const PlanningEvent& e : store->events()) existing.insert(e.date + "|" + ScheduleParser::compareKey(e.title));
    int alreadyThere = 0;
    m_table->blockSignals(true);
    for (const ParsedEvent& e : events) {
        const bool dup = existing.contains(e.date.toString(Qt::ISODate) + "|" + ScheduleParser::compareKey(e.title));
        const bool outOfSeason = e.date < kSeasonStart || e.date > kSeasonEnd;
        QString remark;
        if (dup) { remark = "Déjà dans le planning"; ++alreadyThere; }
        else if (outOfSeason) remark = "Hors saison 2026/2027";
        addRow(e, !dup && !outOfSeason, remark);
    }
    m_table->blockSignals(false);

    if (events.isEmpty()) {
        m_summary->setText("⚠️ Aucune date n'a été reconnue automatiquement dans ce PDF. Regardez « Voir le texte lu » pour "
                           "vérifier ce que contient le fichier, ou ajoutez les événements à la main avec « Ajouter une ligne ».");
    } else {
        m_summary->setText(QString("%1 événement(s) trouvé(s)%2. Vérifiez et corrigez si besoin (date, nom, catégorie), "
                                   "décochez ce qui ne doit pas être ajouté, puis cliquez sur « Importer ».")
                               .arg(events.size())
                               .arg(alreadyThere ? QString(", dont %1 déjà dans le planning (décochés)").arg(alreadyThere) : QString()));
    }

    auto* tools = new QHBoxLayout;
    auto* checkAll = new QPushButton("☑ Tout cocher");
    auto* uncheckAll = new QPushButton("☐ Tout décocher");
    auto* addLine = new QPushButton("➕ Ajouter une ligne");
    auto* delLine = new QPushButton("🗑️ Supprimer la ligne");
    auto* raw = new QPushButton("📄 Voir le texte lu dans le PDF");
    tools->addWidget(checkAll);
    tools->addWidget(uncheckAll);
    tools->addWidget(addLine);
    tools->addWidget(delLine);
    tools->addStretch();
    tools->addWidget(raw);
    layout->addLayout(tools);
    connect(checkAll, &QPushButton::clicked, this, [this] { setAllChecked(true); });
    connect(uncheckAll, &QPushButton::clicked, this, [this] { setAllChecked(false); });
    connect(addLine, &QPushButton::clicked, this, [this] {
        addRow({kSeasonStart, QString(), "spectacle", QString()}, true, "Ajouté à la main");
        m_table->scrollToBottom();
        m_table->editItem(m_table->item(m_table->rowCount() - 1, ColTitle));
    });
    connect(delLine, &QPushButton::clicked, this, [this] {
        const int r = m_table->currentRow();
        if (r >= 0) m_table->removeRow(r);
        updateImportButton();
    });
    connect(raw, &QPushButton::clicked, this, &ImportDialog::showRawText);

    m_attach = new QCheckBox("📎 Joindre aussi ce PDF à chaque événement importé (consultable depuis le calendrier)");
    m_attach->setChecked(true);
    layout->addWidget(m_attach);

    auto* actions = new QHBoxLayout;
    auto* cancel = new QPushButton("Annuler");
    m_import = new QPushButton;
    m_import->setObjectName("primary");
    actions->addStretch();
    actions->addWidget(cancel);
    actions->addWidget(m_import);
    layout->addLayout(actions);
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_import, &QPushButton::clicked, this, &ImportDialog::doImport);
    updateImportButton();
}

void ImportDialog::addRow(const ParsedEvent& e, bool checked, const QString& remark)
{
    const int r = m_table->rowCount();
    m_table->insertRow(r);

    auto* check = new QTableWidgetItem;
    check->setFlags(Qt::ItemIsUserCheckable | Qt::ItemIsEnabled | Qt::ItemIsSelectable);
    check->setCheckState(checked ? Qt::Checked : Qt::Unchecked);
    m_table->setItem(r, ColCheck, check);

    auto* date = new QDateEdit(e.date.isValid() ? e.date : kSeasonStart);
    date->setCalendarPopup(true);
    date->setDisplayFormat("ddd dd/MM/yyyy");
    m_table->setCellWidget(r, ColDate, date);

    auto* title = new QTableWidgetItem(e.title);
    title->setToolTip(e.source.isEmpty() ? QString() : "Lu dans le PDF : " + e.source);
    m_table->setItem(r, ColTitle, title);

    auto* type = new QComboBox;
    for (const QString& t : kTypes) type->addItem(Theme::typeLabel(t), t);
    type->setCurrentIndex(std::max(0, int(kTypes.indexOf(e.type))));
    m_table->setCellWidget(r, ColType, type);

    auto* rem = new QTableWidgetItem(remark);
    rem->setFlags(Qt::ItemIsEnabled);
    rem->setForeground(remark.isEmpty() ? Theme::textMuted : QColor("#f5b041"));
    rem->setToolTip(e.source);
    m_table->setItem(r, ColRemark, rem);
    updateImportButton();
}

void ImportDialog::setAllChecked(bool on)
{
    for (int r = 0; r < m_table->rowCount(); ++r) m_table->item(r, ColCheck)->setCheckState(on ? Qt::Checked : Qt::Unchecked);
    updateImportButton();
}

void ImportDialog::updateImportButton()
{
    if (!m_import) return;
    int n = 0;
    for (int r = 0; r < m_table->rowCount(); ++r)
        if (m_table->item(r, ColCheck) && m_table->item(r, ColCheck)->checkState() == Qt::Checked) ++n;
    m_import->setText(QString("📥 Importer dans le calendrier (%1)").arg(n));
    m_import->setEnabled(n > 0);
}

void ImportDialog::showRawText()
{
    QDialog d(this);
    d.setWindowTitle("Texte lu dans le PDF");
    d.resize(760, 600);
    auto* l = new QVBoxLayout(&d);
    auto* edit = new QPlainTextEdit(m_rawText.isEmpty() ? QString("(aucun texte)") : m_rawText);
    edit->setReadOnly(true);
    edit->setStyleSheet("background:#1c1c1c; font-family: Consolas, monospace;");
    auto* close = new QPushButton("Fermer");
    connect(close, &QPushButton::clicked, &d, &QDialog::accept);
    l->addWidget(edit);
    l->addWidget(close, 0, Qt::AlignRight);
    d.exec();
}

void ImportDialog::doImport()
{
    QList<PlanningEvent> evts;
    for (int r = 0; r < m_table->rowCount(); ++r) {
        if (m_table->item(r, ColCheck)->checkState() != Qt::Checked) continue;
        const QString title = m_table->item(r, ColTitle)->text().trimmed();
        if (title.isEmpty()) {
            QMessageBox::warning(this, "Import", QString("⚠️ La ligne %1 n'a pas de nom d'événement.").arg(r + 1));
            m_table->setCurrentCell(r, ColTitle);
            return;
        }
        const QDate d = static_cast<QDateEdit*>(m_table->cellWidget(r, ColDate))->date();
        const QString type = static_cast<QComboBox*>(m_table->cellWidget(r, ColType))->currentData().toString();
        evts.append({QString(), d.toString(Qt::ISODate), title, type});
    }
    const QStringList ids = m_store->importEvents(evts);
    if (m_attach->isChecked() && !ids.isEmpty()) m_store->attachPdf(ids, m_pdfPath);
    m_imported = ids.size();
    accept();
}
