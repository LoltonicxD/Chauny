#include "MainWindow.h"
#include "DashboardPage.h"
#include "DataStore.h"
#include "EventDialog.h"
#include "ImportDialog.h"
#include "PdfImport.h"
#include "ScheduleParser.h"
#include "PlanningPage.h"
#include "StockDialog.h"
#include "StockPage.h"

#include <QApplication>
#include <QButtonGroup>
#include <QFileDialog>
#include <QMessageBox>
#include <QStandardPaths>
#include <QDate>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QStackedWidget>
#include <QStatusBar>
#include <QVBoxLayout>

MainWindow::MainWindow(DataStore* store, QWidget* parent)
    : QMainWindow(parent)
    , m_store(store)
{
    setWindowTitle("Régie Technique - Spectacle Chauny");
    resize(1360, 860);

    auto* central = new QWidget;
    auto* layout = new QVBoxLayout(central);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    // Barre de navigation
    auto* top = new QWidget;
    top->setObjectName("topbar");
    top->setAttribute(Qt::WA_StyledBackground);
    auto* tl = new QHBoxLayout(top);
    tl->setContentsMargins(18, 8, 18, 8);
    auto* logo = new QPushButton("🎭 Spectacle Chauny / Régie");
    logo->setFlat(true);
    logo->setCursor(Qt::PointingHandCursor);
    logo->setStyleSheet("QPushButton { border:none; background:transparent; font-size:13pt; font-weight:900; color:#e67e22; }");
    connect(logo, &QPushButton::clicked, this, [this] { navigate(0); });
    tl->addWidget(logo);
    tl->addSpacing(20);

    auto* group = new QButtonGroup(this);
    const char* labels[] = {"Tableau de bord", "Stock Gélatines", "Planning Saison"};
    for (int i = 0; i < 3; ++i) {
        m_nav[i] = new QPushButton(labels[i]);
        m_nav[i]->setObjectName("nav");
        m_nav[i]->setCheckable(true);
        m_nav[i]->setCursor(Qt::PointingHandCursor);
        group->addButton(m_nav[i], i);
        tl->addWidget(m_nav[i]);
    }
    connect(group, &QButtonGroup::idClicked, this, &MainWindow::navigate);
    tl->addStretch();

    m_statusDot = new QLabel("●");
    m_statusText = new QLabel("Connexion Firebase...");
    m_statusText->setStyleSheet("color:#95a5a6;");
    tl->addWidget(m_statusDot);
    tl->addWidget(m_statusText);
    tl->addSpacing(12);
    m_roleBadge = new QLabel;
    tl->addWidget(m_roleBadge);
    auto* logout = new QPushButton("Déconnexion");
    logout->setStyleSheet("QPushButton { border:1px solid #c0392b; color:#ec7063; } QPushButton:hover { background:#c0392b; color:white; }");
    connect(logout, &QPushButton::clicked, this, &MainWindow::logoutRequested);
    tl->addWidget(logout);
    layout->addWidget(top);

    // Pages
    m_stack = new QStackedWidget;
    m_dashboard = new DashboardPage;
    m_stock = new StockPage(store);
    m_planning = new PlanningPage(store);
    m_stack->addWidget(m_dashboard);
    m_stack->addWidget(m_stock);
    m_stack->addWidget(m_planning);
    layout->addWidget(m_stack, 1);

    auto* footer = new QLabel("Service Technique - Salle de Spectacle de Chauny • Application PC v3.0 • Synchronisé Firebase");
    footer->setAlignment(Qt::AlignCenter);
    footer->setStyleSheet("color:#555; padding:6px; font-size:8.5pt;");
    layout->addWidget(footer);
    setCentralWidget(central);

    connect(m_dashboard, &DashboardPage::goStock, this, [this] { navigate(1); });
    connect(m_dashboard, &DashboardPage::goPlanning, this, [this] { navigate(2); });
    connect(m_dashboard, &DashboardPage::openStockAdmin, this, [this] { navigate(1); openStockDialog(); });
    connect(m_dashboard, &DashboardPage::openAddEvent, this, [this] {
        navigate(2);
        openNewEvent(QDate::currentDate() >= QDate(2026, 9, 1) && QDate::currentDate() <= QDate(2027, 7, 31)
                         ? QDate::currentDate().toString(Qt::ISODate) : "2026-09-01", {});
    });
    connect(m_stock, &StockPage::editGel, this, [this](const QString& ref) { openStockDialog(ref); });
    connect(m_stock, &StockPage::openStockAdmin, this, [this] { openStockDialog(); });
    connect(m_planning, &PlanningPage::newEventRequested, this, &MainWindow::openNewEvent);
    connect(m_planning, &PlanningPage::eventOpened, this, &MainWindow::openEvent);
    connect(m_planning, &PlanningPage::importPdfRequested, this, &MainWindow::importPdf);
    connect(m_dashboard, &DashboardPage::importPdf, this, [this] { navigate(2); importPdf(); });

    auto applyStatus = [this](bool online, const QString& text) {
        m_statusDot->setStyleSheet(QString("color:%1; font-size:12pt;").arg(online ? "#27ae60" : "#c0392b"));
        m_statusText->setText(text);
    };
    connect(store, &DataStore::statusChanged, this, applyStatus);
    connect(store, &DataStore::message, this, [this](const QString& msg) { statusBar()->showMessage(msg, 3500); });
    m_statusDot->setStyleSheet("color:#f39c12; font-size:12pt;");
    if (!store->statusText().isEmpty() && store->statusText() != "Connexion Firebase...")
        applyStatus(store->isOnline(), store->statusText());
    navigate(0);
}

void MainWindow::setSession(const UserSession& session)
{
    m_session = session;
    const bool admin = session.isAdmin();
    if (admin) {
        m_roleBadge->setText("Profil : Administrateur");
        m_roleBadge->setStyleSheet("background:#e67e22; color:white; border-radius:10px; padding:4px 10px; font-weight:bold;");
    } else {
        m_roleBadge->setText(QString("Profil : %1 (Lecture)").arg(session.displayName));
        m_roleBadge->setStyleSheet("background:#2980b9; color:white; border-radius:10px; padding:4px 10px; font-weight:bold;");
    }
    m_dashboard->setAdmin(admin);
    m_stock->setAdmin(admin);
    m_planning->setAdmin(admin);
    navigate(0);
}

void MainWindow::navigate(int page)
{
    m_stack->setCurrentIndex(page);
    m_nav[page]->setChecked(true);
}

void MainWindow::openStockDialog(const QString& ref)
{
    if (!m_session.isAdmin()) return;
    StockDialog dlg(m_store, ref, this);
    dlg.exec();
}

void MainWindow::openNewEvent(const QString& date, const QStringList& pdfs)
{
    if (!m_session.isAdmin()) return;
    EventDialog dlg(m_store, date, pdfs, this);
    dlg.exec();
}

void MainWindow::openEvent(const QString& id)
{
    EventDialog dlg(m_store, id, !m_session.isAdmin(), this);
    dlg.exec();
}

void MainWindow::importPdf()
{
    if (!m_session.isAdmin()) return;
    if (!PdfImport::available()) {
        QMessageBox::warning(this, "Import PDF", "Cette version a été compilée sans le module Qt PDF : la lecture des PDF est indisponible.");
        return;
    }
    const QString path = QFileDialog::getOpenFileName(this, "Choisir l'emploi du temps (PDF)",
                                                      QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation),
                                                      "Documents PDF (*.pdf *.PDF)");
    if (path.isEmpty()) return;

    QApplication::setOverrideCursor(Qt::WaitCursor);
    QString error;
    const QString text = PdfImport::extractText(path, &error);
    const QList<ParsedEvent> events = ScheduleParser::parse(text);
    QApplication::restoreOverrideCursor();

    if (text.trimmed().isEmpty()) {
        QMessageBox::warning(this, "Import PDF", "⚠️ " + error);
        return;
    }
    ImportDialog dlg(m_store, path, events, text, this);
    if (dlg.exec() == QDialog::Accepted && dlg.importedCount() > 0)
        statusBar()->showMessage(QString("📥 %1 événement(s) ajouté(s) au calendrier depuis le PDF").arg(dlg.importedCount()), 6000);
}
