#include "EventDialog.h"
#include "DataStore.h"
#include "PdfViewer.h"
#include "Theme.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QMimeData>
#include <QPushButton>
#include <QStandardPaths>
#include <QVBoxLayout>

namespace {
const QDate kSeasonStart(2026, 9, 1);
const QDate kSeasonEnd(2027, 7, 31);
// Données d'un élément de la liste PDF : "src:<chemin>" (à ajouter) ou "stored:<nom>" (déjà joint)
const int kPdfRole = Qt::UserRole + 1;
}

EventDialog::EventDialog(DataStore* store, const QString& date, const QStringList& pdfs, QWidget* parent)
    : QDialog(parent)
    , m_store(store)
{
    build();
    m_heading->setText("🗓️ Ajouter un événement au planning");
    const QDate d = QDate::fromString(date, Qt::ISODate);
    m_start->setDate(d.isValid() ? d : kSeasonStart);
    m_end->setDate(m_start->date());
    addPdfFiles(pdfs);
    // Titre pré-rempli avec le nom du PDF déposé
    if (!pdfs.isEmpty()) m_title->setText(QFileInfo(pdfs.first()).completeBaseName());
    m_delete->hide();
}

EventDialog::EventDialog(DataStore* store, const QString& eventId, bool readOnly, QWidget* parent)
    : QDialog(parent)
    , m_store(store)
    , m_eventId(eventId)
    , m_readOnly(readOnly)
{
    build();
    const PlanningEvent* evt = store->findEvent(eventId);
    if (evt) {
        m_title->setText(evt->title);
        m_start->setDate(QDate::fromString(evt->date, Qt::ISODate));
        const int idx = m_type->findData(evt->type.toLower());
        m_type->setCurrentIndex(idx < 0 ? 0 : idx);
        for (const QString& f : store->attachments(eventId)) {
            auto* it = new QListWidgetItem("📄 " + DataStore::displayName(f), m_pdfs);
            it->setData(kPdfRole, "stored:" + f);
        }
    }
    m_multi->hide();
    m_end->hide();
    if (readOnly) {
        m_heading->setText("📅 " + (evt ? evt->title : QString("Événement")));
        m_title->setReadOnly(true);
        m_start->setReadOnly(true);
        m_type->setEnabled(false);
        m_addPdf->hide();
        m_removePdf->hide();
        m_delete->hide();
        m_save->hide();
        m_dropHint->hide();
        setAcceptDrops(false);
    } else {
        m_heading->setText("✏️ Modifier l'événement");
    }
    updatePdfButtons();
}

void EventDialog::build()
{
    setWindowTitle("Planning Saison 2026 / 2027");
    setMinimumWidth(520);
    setAcceptDrops(true);
    auto* layout = new QVBoxLayout(this);
    layout->setSpacing(10);

    m_heading = new QLabel;
    m_heading->setStyleSheet("font-size: 14pt; font-weight: 800;");
    layout->addWidget(m_heading);

    auto* form = new QFormLayout;
    m_title = new QLineEdit;
    m_title->setPlaceholderText("Ex : Concert Orchestre, Montage Lumière...");
    form->addRow("Nom de l'événement / Spectacle", m_title);

    m_start = new QDateEdit;
    m_start->setCalendarPopup(true);
    m_start->setDisplayFormat("dddd dd MMMM yyyy");
    m_start->setDateRange(kSeasonStart, kSeasonEnd);
    form->addRow("Date de début", m_start);

    m_multi = new QCheckBox("Sur plusieurs jours, jusqu'au :");
    m_end = new QDateEdit;
    m_end->setCalendarPopup(true);
    m_end->setDisplayFormat("dddd dd MMMM yyyy");
    m_end->setDateRange(kSeasonStart, kSeasonEnd);
    m_end->setEnabled(false);
    connect(m_multi, &QCheckBox::toggled, m_end, &QWidget::setEnabled);
    connect(m_start, &QDateEdit::dateChanged, this, [this](const QDate& d) {
        if (m_end->date() < d) m_end->setDate(d);
    });
    form->addRow(m_multi, m_end);

    m_type = new QComboBox;
    m_type->addItem("🟠 Spectacle", "spectacle");
    m_type->addItem("🟡 Scolaire", "scolaire");
    m_type->addItem("🟢 Résidence", "residence");
    m_type->addItem("🔵 Location", "location");
    m_type->addItem("🔴 Maintenance / Technique", "maintenance");
    form->addRow("Catégorie / Type d'accueil", m_type);
    layout->addLayout(form);

    // --- PDF joints ---
    auto* pdfTitle = new QLabel("📎 Documents PDF joints (fiche technique, plan de feux, contrat...)");
    pdfTitle->setStyleSheet("font-weight: bold; margin-top: 6px;");
    layout->addWidget(pdfTitle);
    m_pdfs = new QListWidget;
    m_pdfs->setMinimumHeight(110);
    connect(m_pdfs, &QListWidget::itemDoubleClicked, this, &EventDialog::openSelectedPdf);
    connect(m_pdfs, &QListWidget::itemSelectionChanged, this, &EventDialog::updatePdfButtons);
    layout->addWidget(m_pdfs);

    m_dropHint = new QLabel("Astuce : vous pouvez aussi glisser-déposer des PDF dans cette fenêtre.");
    m_dropHint->setStyleSheet("color:#95a5a6; font-size:9pt;");
    layout->addWidget(m_dropHint);

    auto* pdfButtons = new QHBoxLayout;
    m_addPdf = new QPushButton("➕ Ajouter un PDF…");
    m_openPdf = new QPushButton("👁️ Ouvrir");
    m_removePdf = new QPushButton("✖ Retirer");
    pdfButtons->addWidget(m_addPdf);
    pdfButtons->addWidget(m_openPdf);
    pdfButtons->addWidget(m_removePdf);
    pdfButtons->addStretch();
    layout->addLayout(pdfButtons);
    connect(m_addPdf, &QPushButton::clicked, this, &EventDialog::browsePdf);
    connect(m_openPdf, &QPushButton::clicked, this, &EventDialog::openSelectedPdf);
    connect(m_removePdf, &QPushButton::clicked, this, &EventDialog::removeSelectedPdf);

    auto* actions = new QHBoxLayout;
    m_delete = new QPushButton("🗑️ Supprimer");
    m_delete->setObjectName("danger");
    auto* cancel = new QPushButton("Fermer");
    m_save = new QPushButton("💾 Enregistrer");
    m_save->setObjectName("primary");
    actions->addWidget(m_delete);
    actions->addStretch();
    actions->addWidget(cancel);
    actions->addWidget(m_save);
    layout->addSpacing(6);
    layout->addLayout(actions);
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_save, &QPushButton::clicked, this, &EventDialog::save);
    connect(m_delete, &QPushButton::clicked, this, &EventDialog::remove);
    updatePdfButtons();
}

void EventDialog::updatePdfButtons()
{
    const bool sel = m_pdfs->currentItem() != nullptr && !m_pdfs->selectedItems().isEmpty();
    m_openPdf->setEnabled(sel);
    m_removePdf->setEnabled(sel);
    if (m_pdfs->count() == 0 && m_readOnly) {
        if (m_pdfs->findItems("Aucun PDF", Qt::MatchStartsWith).isEmpty()) {
            auto* it = new QListWidgetItem("Aucun PDF joint à cet événement.", m_pdfs);
            it->setFlags(Qt::NoItemFlags);
        }
    }
}

void EventDialog::addPdfFiles(const QStringList& paths)
{
    for (const QString& p : paths) {
        if (QFileInfo(p).suffix().compare("pdf", Qt::CaseInsensitive) != 0) continue;
        auto* it = new QListWidgetItem("🆕 " + QFileInfo(p).fileName(), m_pdfs);
        it->setData(kPdfRole, "src:" + p);
        it->setToolTip(p);
    }
    updatePdfButtons();
}

void EventDialog::browsePdf()
{
    const QStringList files = QFileDialog::getOpenFileNames(
        this, "Choisir un ou plusieurs PDF",
        QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation), "Documents PDF (*.pdf *.PDF)");
    addPdfFiles(files);
}

void EventDialog::openSelectedPdf()
{
    QListWidgetItem* it = m_pdfs->currentItem();
    if (!it) return;
    const QString data = it->data(kPdfRole).toString();
    if (data.startsWith("src:")) PdfViewer::open(data.mid(4), QFileInfo(data.mid(4)).fileName(), this);
    else if (data.startsWith("stored:")) PdfViewer::open(m_store->pdfPath(data.mid(7)), DataStore::displayName(data.mid(7)), this);
}

void EventDialog::removeSelectedPdf()
{
    QListWidgetItem* it = m_pdfs->currentItem();
    if (!it) return;
    const QString data = it->data(kPdfRole).toString();
    if (data.startsWith("stored:")) m_removed << data.mid(7);
    delete it;
    updatePdfButtons();
}

void EventDialog::dragEnterEvent(QDragEnterEvent* e)
{
    if (m_readOnly || !e->mimeData()->hasUrls()) return;
    for (const QUrl& u : e->mimeData()->urls())
        if (u.isLocalFile() && QFileInfo(u.toLocalFile()).suffix().compare("pdf", Qt::CaseInsensitive) == 0) {
            e->acceptProposedAction();
            return;
        }
}

void EventDialog::dropEvent(QDropEvent* e)
{
    QStringList paths;
    for (const QUrl& u : e->mimeData()->urls())
        if (u.isLocalFile()) paths << u.toLocalFile();
    addPdfFiles(paths);
    e->acceptProposedAction();
}

void EventDialog::save()
{
    const QString title = m_title->text().trimmed();
    if (title.isEmpty()) {
        QMessageBox::warning(this, "Planning", "⚠️ Merci de renseigner un nom et une date.");
        return;
    }
    const QString start = m_start->date().toString(Qt::ISODate);
    const QString type = m_type->currentData().toString();

    QStringList ids;
    if (m_eventId.isEmpty()) {
        const QString end = m_multi->isChecked() ? m_end->date().toString(Qt::ISODate) : QString();
        ids = m_store->addEvents(title, start, end, type);
    } else {
        m_store->updateEvent({m_eventId, start, title, type});
        ids << m_eventId;
        for (const QString& f : m_removed) m_store->detachPdf(m_eventId, f);
    }
    // Copie des nouveaux PDF et rattachement à l'événement (à chaque jour s'il dure plusieurs jours)
    for (int i = 0; i < m_pdfs->count(); ++i) {
        const QString data = m_pdfs->item(i)->data(kPdfRole).toString();
        if (data.startsWith("src:")) m_store->attachPdf(ids, data.mid(4));
    }
    accept();
}

void EventDialog::remove()
{
    if (m_eventId.isEmpty()) return;
    const auto answer = QMessageBox::question(this, "Supprimer",
                                              "Supprimer cet événement du planning ? Les PDF joints seront aussi retirés.");
    if (answer != QMessageBox::Yes) return;
    m_store->deleteEvent(m_eventId);
    accept();
}
