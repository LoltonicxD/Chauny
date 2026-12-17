#include "StockDialog.h"
#include "DataStore.h"

#include <QComboBox>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QVBoxLayout>

StockDialog::StockDialog(DataStore* store, const QString& ref, QWidget* parent)
    : QDialog(parent)
    , m_store(store)
{
    setWindowTitle("⚙️ Gestion du Stock Gélatine");
    setMinimumWidth(480);
    auto* layout = new QVBoxLayout(this);
    layout->setSpacing(10);

    layout->addWidget(new QLabel("Sélectionner la gélatine LEE"));
    m_gel = new QComboBox;
    for (const Gel& g : store->gels()) m_gel->addItem(QString("LEE %1 — %2").arg(g.ref, g.nom), g.ref);
    layout->addWidget(m_gel);

    auto* info = new QFrame;
    info->setStyleSheet("background:#181818; border-radius:10px;");
    auto* infoL = new QHBoxLayout(info);
    m_swatch = new QLabel;
    m_swatch->setFixedSize(44, 44);
    m_gelTitle = new QLabel;
    m_gelTitle->setStyleSheet("font-weight: 800; font-size: 11pt;");
    m_gelInfo = new QLabel;
    m_gelInfo->setStyleSheet("color: #95a5a6;");
    auto* txt = new QVBoxLayout;
    txt->addWidget(m_gelTitle);
    txt->addWidget(m_gelInfo);
    infoL->addWidget(m_swatch);
    infoL->addLayout(txt, 1);
    layout->addWidget(info);

    layout->addWidget(new QLabel("Statut de disponibilité"));
    m_status = new QComboBox;
    m_status->addItem("✅ EN STOCK (Disponible)", true);
    m_status->addItem("❌ MANQUANT / RUPTURE", false);
    layout->addWidget(m_status);

    layout->addWidget(new QLabel("Quantités par format :"));
    auto* grid = new QGridLayout;
    auto makeBox = [&](const QString& label, const QString& color, QSpinBox*& spin, int row, int col) {
        auto* box = new QFrame;
        box->setStyleSheet(QString("QFrame { background:#1b1b1b; border:1px solid %1; border-radius:8px; }").arg(color));
        auto* bl = new QVBoxLayout(box);
        auto* l = new QLabel(label);
        l->setStyleSheet(QString("color:%1; font-weight:bold; border:none;").arg(color));
        spin = new QSpinBox;
        spin->setRange(0, 9999);
        spin->setAlignment(Qt::AlignCenter);
        bl->addWidget(l);
        bl->addWidget(spin);
        grid->addWidget(box, row, col);
        connect(spin, qOverload<int>(&QSpinBox::valueChanged), this, &StockDialog::onQtyChanged);
    };
    makeBox("🔦 PC 1 kW", "#5dade2", m_pc1, 0, 0);
    makeBox("🔦 PC 2 kW", "#bb8fce", m_pc2, 0, 1);
    makeBox("🎞️ Rouleau", "#f5b041", m_rouleau, 1, 0);
    makeBox("✂️ Découpe", "#48c9b0", m_decoupe, 1, 1);
    layout->addLayout(grid);

    m_recap = new QLabel;
    m_recap->setStyleSheet("background:#181818; padding:10px; border-radius:8px; color:#e67e22; font-weight:bold;");
    layout->addWidget(m_recap);

    auto* buttons = new QHBoxLayout;
    auto* cancel = new QPushButton("Annuler");
    auto* save = new QPushButton("💾 Enregistrer");
    save->setObjectName("primary");
    buttons->addStretch();
    buttons->addWidget(cancel);
    buttons->addWidget(save);
    layout->addLayout(buttons);

    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(save, &QPushButton::clicked, this, &StockDialog::save);
    connect(m_gel, qOverload<int>(&QComboBox::currentIndexChanged), this, [this] { loadGel(m_gel->currentData().toString()); });
    connect(m_status, qOverload<int>(&QComboBox::currentIndexChanged), this, &StockDialog::onStatusChanged);

    const int idx = ref.isEmpty() ? 0 : m_gel->findData(ref);
    m_gel->setCurrentIndex(idx < 0 ? 0 : idx);
    loadGel(m_gel->currentData().toString());
}

void StockDialog::loadGel(const QString& ref)
{
    m_loading = true;
    const Gel* gel = nullptr;
    for (const Gel& g : m_store->gels())
        if (g.ref == ref) gel = &g;
    if (!gel) { m_loading = false; return; }
    const StockItem s = m_store->stockFor(ref);
    m_swatch->setStyleSheet(QString("background:%1; border:2px solid #555; border-radius:22px;").arg(gel->hex));
    m_gelTitle->setText(QString("LEE %1 — %2").arg(gel->ref, gel->nom));
    m_gelInfo->setText(QString("Actuellement : %1 • %2 PC 1kW • %3 PC 2kW • %4 Rouleau • %5 Découpe")
                           .arg(s.inStock ? "En stock" : "Manquant").arg(s.pc1).arg(s.pc2).arg(s.rouleau).arg(s.decoupe));
    m_status->setCurrentIndex(s.inStock ? 0 : 1);
    m_pc1->setValue(s.inStock ? s.pc1 : 0);
    m_pc2->setValue(s.inStock ? s.pc2 : 0);
    m_rouleau->setValue(s.inStock ? s.rouleau : 0);
    m_decoupe->setValue(s.inStock ? s.decoupe : 0);
    if (s.inStock && s.total() == 0) m_pc1->setValue(1);
    m_loading = false;
    updateRecap();
}

void StockDialog::onStatusChanged()
{
    if (m_loading) return;
    m_loading = true;
    if (!m_status->currentData().toBool()) {
        m_pc1->setValue(0);
        m_pc2->setValue(0);
        m_rouleau->setValue(0);
        m_decoupe->setValue(0);
    } else if (m_pc1->value() + m_pc2->value() + m_rouleau->value() + m_decoupe->value() == 0) {
        m_pc1->setValue(1);
    }
    m_loading = false;
    updateRecap();
}

void StockDialog::onQtyChanged()
{
    if (m_loading) return;
    // Saisir une quantité > 0 repasse automatiquement en "EN STOCK"
    const int sum = m_pc1->value() + m_pc2->value() + m_rouleau->value() + m_decoupe->value();
    QSignalBlocker b(m_status);
    m_status->setCurrentIndex(sum > 0 ? 0 : 1);
    updateRecap();
}

void StockDialog::updateRecap()
{
    m_recap->setText(QString("Récapitulatif : %1 PC 1kW • %2 PC 2kW • %3 Rouleau • %4 Découpe")
                         .arg(m_pc1->value()).arg(m_pc2->value()).arg(m_rouleau->value()).arg(m_decoupe->value()));
}

void StockDialog::save()
{
    StockItem s;
    const bool in = m_status->currentData().toBool();
    const bool any = m_pc1->value() + m_pc2->value() + m_rouleau->value() + m_decoupe->value() > 0;
    s.inStock = in && any;
    if (s.inStock) {
        s.pc1 = m_pc1->value();
        s.pc2 = m_pc2->value();
        s.rouleau = m_rouleau->value();
        s.decoupe = m_decoupe->value();
    }
    m_store->setStock(m_gel->currentData().toString(), s);
    accept();
}
