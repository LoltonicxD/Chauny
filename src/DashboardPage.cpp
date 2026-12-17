#include "DashboardPage.h"

#include <QFrame>
#include <QGridLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPushButton>
#include <QVBoxLayout>
#include <functional>

namespace {
class Card : public QFrame {
public:
    Card(const QString& icon, const QString& title, const QString& desc, bool enabled, std::function<void()> onClick)
        : m_onClick(std::move(onClick))
    {
        setObjectName("card");
        setMinimumSize(240, 170);
        setCursor(enabled ? Qt::PointingHandCursor : Qt::ForbiddenCursor);
        auto* l = new QVBoxLayout(this);
        l->setContentsMargins(20, 18, 20, 18);
        auto* i = new QLabel(icon);
        i->setStyleSheet("font-size: 26pt;");
        auto* t = new QLabel(title);
        t->setStyleSheet("font-size: 13pt; font-weight: 800;");
        auto* d = new QLabel(desc);
        d->setWordWrap(true);
        d->setStyleSheet("color: #95a5a6;");
        l->addWidget(i);
        l->addWidget(t);
        l->addWidget(d);
        l->addStretch();
        if (!enabled) setStyleSheet("QFrame#card { color: #777; } QLabel { color: #777; }");
        m_enabled = enabled;
    }

protected:
    void mouseReleaseEvent(QMouseEvent* e) override
    {
        if (m_enabled && e->button() == Qt::LeftButton && rect().contains(e->pos()) && m_onClick) m_onClick();
    }

private:
    std::function<void()> m_onClick;
    bool m_enabled = true;
};
} // namespace

DashboardPage::DashboardPage(QWidget* parent)
    : QWidget(parent)
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(40, 30, 40, 30);
    layout->setSpacing(16);

    auto* title = new QLabel("Gestion du Parc Lumière");
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet("font-size: 26pt; font-weight: 900;");
    auto* subtitle = new QLabel("Bienvenue sur l'outil technique de la salle de spectacle de Chauny. Gérez vos consommables "
                                "par format (PC 1 kW, PC 2 kW, Rouleau, Découpe), le planning de la saison et les PDF "
                                "associés (fiches techniques, plans de feux...).");
    subtitle->setAlignment(Qt::AlignCenter);
    subtitle->setWordWrap(true);
    subtitle->setStyleSheet("color: #95a5a6; font-size: 11pt;");
    auto* btn = new QPushButton("Accéder au Stock Immédiatement");
    btn->setObjectName("primary");
    btn->setCursor(Qt::PointingHandCursor);
    connect(btn, &QPushButton::clicked, this, &DashboardPage::goStock);

    layout->addWidget(title);
    layout->addWidget(subtitle);
    auto* btnRow = new QHBoxLayout;
    btnRow->addStretch();
    btnRow->addWidget(btn);
    btnRow->addStretch();
    layout->addLayout(btnRow);
    layout->addSpacing(10);

    auto* grid = new QGridLayout;
    grid->setSpacing(18);
    auto* stock = new Card("🎨", "Stock Gélatines", "Inventaire complet des filtres LEE avec détail PC 1 kW, PC 2 kW, Rouleaux et Découpes.",
                           true, [this] { emit goStock(); });
    auto* lamps = new Card("💡", "Inventaire Lampes", "Gestion des ampoules HMI, Tungstène et LEDs. (Module en construction)", false, nullptr);
    auto* planning = new Card("📅", "Planning Salle", "Calendrier de la saison 2026 / 2027 avec les PDF joints à chaque événement.",
                              true, [this] { emit goPlanning(); });
    auto* stockAdmin = new Card("⚙️", "Menu Stock (Admin)", "Modifier les quantités PC 1 kW, PC 2 kW, Rouleau, Découpe et la disponibilité.",
                                true, [this] { emit openStockAdmin(); });
    auto* addEvt = new Card("🗓️", "Ajouter un Événement (Admin)", "Planifier un spectacle, une résidence, une location ou une maintenance, et y joindre des PDF.",
                            true, [this] { emit openAddEvent(); });
    grid->addWidget(stock, 0, 0);
    grid->addWidget(lamps, 0, 1);
    grid->addWidget(planning, 0, 2);
    grid->addWidget(stockAdmin, 1, 0);
    grid->addWidget(addEvt, 1, 1);
    auto* importCard = new Card("📥", "Importer un planning PDF (Admin)",
                                "Choisissez un emploi du temps en PDF : les dates et les spectacles sont lus et ajoutés au calendrier automatiquement.",
                                true, [this] { emit importPdf(); });
    grid->addWidget(importCard, 1, 2);
    m_adminCards = {stockAdmin, addEvt, importCard};
    layout->addLayout(grid);
    layout->addStretch();
}

void DashboardPage::setAdmin(bool admin)
{
    for (QWidget* w : m_adminCards) w->setVisible(admin);
}
