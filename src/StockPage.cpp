#include "StockPage.h"
#include "DataStore.h"
#include "Theme.h"

#include <QButtonGroup>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QStyledItemDelegate>
#include <QVBoxLayout>

namespace {
enum Roles { RefRole = Qt::UserRole + 1, NameRole, HexRole, InStockRole, Pc1Role, Pc2Role, RouleauRole, DecoupeRole, AdminRole };

const QSize kCardSize(210, 250);

// Dessine une "carte" gélatine comme dans la version web
class GelDelegate : public QStyledItemDelegate {
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    QSize sizeHint(const QStyleOptionViewItem&, const QModelIndex&) const override { return kCardSize; }

    void paint(QPainter* p, const QStyleOptionViewItem& opt, const QModelIndex& idx) const override
    {
        p->save();
        p->setRenderHint(QPainter::Antialiasing);
        const QRectF r = QRectF(opt.rect).adjusted(6, 6, -6, -6);
        const bool inStock = idx.data(InStockRole).toBool();
        const bool hover = opt.state & QStyle::State_MouseOver;
        const bool admin = idx.data(AdminRole).toBool();

        p->setOpacity(inStock ? 1.0 : 0.55);
        QPainterPath path;
        path.addRoundedRect(r, 12, 12);
        p->fillPath(path, Theme::secondary);
        QColor border = inStock ? Theme::success : QColor("#333");
        if (hover && admin) border = Theme::accent;
        p->setPen(QPen(border, inStock || (hover && admin) ? 2 : 1));
        p->drawPath(path);

        // Pastille couleur
        QColor swatch(idx.data(HexRole).toString());
        if (!inStock) {
            const int g = qGray(swatch.rgb());
            swatch = QColor(g, g, g).lighter(110);
        }
        const QRectF sw(r.center().x() - 28, r.top() + 12, 56, 56);
        p->setPen(QPen(QColor("#555"), 2));
        p->setBrush(swatch);
        p->drawEllipse(sw);

        // Référence + nom
        p->setPen(Theme::accent);
        QFont f = opt.font;
        f.setBold(true);
        f.setPointSizeF(f.pointSizeF() + 2);
        p->setFont(f);
        p->drawText(QRectF(r.left(), sw.bottom() + 6, r.width(), 22), Qt::AlignCenter, "LEE " + idx.data(RefRole).toString());
        f.setPointSizeF(opt.font.pointSizeF());
        f.setBold(false);
        p->setFont(f);
        p->setPen(Theme::textMain);
        const QString name = p->fontMetrics().elidedText(idx.data(NameRole).toString(), Qt::ElideRight, int(r.width() - 16));
        p->drawText(QRectF(r.left(), sw.bottom() + 28, r.width(), 18), Qt::AlignCenter, name);

        // Statut
        const QString status = inStock ? "EN STOCK" : "MANQUANT";
        f.setBold(true);
        f.setPointSizeF(opt.font.pointSizeF() - 1);
        p->setFont(f);
        const int sw2 = p->fontMetrics().horizontalAdvance(status) + 18;
        const QRectF st(r.center().x() - sw2 / 2.0, sw.bottom() + 50, sw2, 20);
        p->setPen(Qt::NoPen);
        p->setBrush(inStock ? QColor("#1e4d2b") : QColor("#4d1e1e"));
        p->drawRoundedRect(st, 10, 10);
        p->setPen(inStock ? QColor("#58d68d") : QColor("#ec7063"));
        p->drawText(st, Qt::AlignCenter, status);

        // Badges formats
        struct B { const char* label; int role; QColor color; };
        const B badges[] = {{"PC 1 kW", Pc1Role, QColor("#5dade2")}, {"PC 2 kW", Pc2Role, QColor("#bb8fce")},
                            {"Rouleau", RouleauRole, QColor("#f5b041")}, {"Découpe", DecoupeRole, QColor("#48c9b0")}};
        const qreal bw = (r.width() - 24) / 2.0;
        const qreal top = st.bottom() + 10;
        int total = 0;
        for (int i = 0; i < 4; ++i) {
            const int q = inStock ? idx.data(badges[i].role).toInt() : 0;
            total += q;
            const QRectF b(r.left() + 8 + (i % 2) * (bw + 8), top + (i / 2) * 32, bw, 28);
            p->setPen(QPen(q > 0 ? badges[i].color : QColor("#3a3a3a"), 1));
            p->setBrush(QColor("#1b1b1b"));
            p->drawRoundedRect(b, 6, 6);
            f.setBold(false);
            f.setPointSizeF(opt.font.pointSizeF() - 1.5);
            p->setFont(f);
            p->setPen(Theme::textMuted);
            p->drawText(b.adjusted(6, 0, 0, 0), Qt::AlignVCenter | Qt::AlignLeft, badges[i].label);
            f.setBold(true);
            f.setPointSizeF(opt.font.pointSizeF());
            p->setFont(f);
            p->setPen(q > 0 ? badges[i].color : QColor("#666"));
            p->drawText(b.adjusted(0, 0, -6, 0), Qt::AlignVCenter | Qt::AlignRight, QString::number(q));
        }

        // Total
        f.setBold(true);
        f.setPointSizeF(opt.font.pointSizeF() - 1);
        p->setFont(f);
        p->setPen(Theme::textMuted);
        p->drawText(QRectF(r.left(), top + 66, r.width(), 18), Qt::AlignCenter,
                    QString("Total : %1 unité(s)").arg(total) + (admin ? "  ✏️" : ""));
        p->restore();
    }
};
} // namespace

StockPage::StockPage(DataStore* store, QWidget* parent)
    : QWidget(parent)
    , m_store(store)
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 18, 24, 12);

    auto* header = new QHBoxLayout;
    auto* title = new QLabel("Catalogue & Disponibilités LEE Filters");
    title->setStyleSheet("font-size: 18pt; font-weight: 800;");
    m_adminBtn = new QPushButton("⚙️ Gérer le Stock (Menu Admin)");
    m_adminBtn->setObjectName("primary");
    connect(m_adminBtn, &QPushButton::clicked, this, &StockPage::openStockAdmin);
    header->addWidget(title);
    header->addStretch();
    header->addWidget(m_adminBtn);
    layout->addLayout(header);

    auto* filters = new QHBoxLayout;
    m_search = new QLineEdit;
    m_search->setPlaceholderText("🔍 Rechercher une référence ou un nom (ex: 204, Blue, 106)...");
    m_search->setClearButtonEnabled(true);
    connect(m_search, &QLineEdit::textChanged, this, &StockPage::refresh);
    filters->addWidget(m_search, 1);

    m_filters = new QButtonGroup(this);
    m_filters->setExclusive(true);
    const QList<QPair<QString, QString>> defs = {{"all", "Tout voir"}, {"stock", "En Stock"}, {"pc1", "PC 1 kW"},
                                                  {"pc2", "PC 2 kW"}, {"rouleau", "Rouleau"}, {"decoupe", "Découpe"}};
    for (const auto& d : defs) {
        auto* b = new QPushButton(d.second);
        b->setCheckable(true);
        b->setChecked(d.first == "all");
        b->setProperty("filter", d.first);
        m_filters->addButton(b);
        filters->addWidget(b);
    }
    connect(m_filters, &QButtonGroup::buttonClicked, this, [this](QAbstractButton* b) {
        m_filter = b->property("filter").toString();
        refresh();
    });
    layout->addLayout(filters);

    m_count = new QLabel;
    m_count->setStyleSheet("color: #95a5a6; font-weight: bold;");
    layout->addWidget(m_count);

    m_list = new QListWidget;
    m_list->setViewMode(QListView::IconMode);
    m_list->setResizeMode(QListView::Adjust);
    m_list->setMovement(QListView::Static);
    m_list->setUniformItemSizes(true);
    m_list->setGridSize(kCardSize);
    m_list->setSpacing(0);
    m_list->setMouseTracking(true);
    m_list->setSelectionMode(QAbstractItemView::NoSelection);
    m_list->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_list->setItemDelegate(new GelDelegate(m_list));
    m_list->setStyleSheet("QListWidget { background: transparent; border: none; }");
    connect(m_list, &QListWidget::itemClicked, this, [this](QListWidgetItem* it) {
        if (m_admin) emit editGel(it->data(RefRole).toString());
    });
    layout->addWidget(m_list, 1);

    connect(store, &DataStore::stockChanged, this, &StockPage::refresh);
    setAdmin(false);
}

void StockPage::setAdmin(bool admin)
{
    m_admin = admin;
    m_adminBtn->setVisible(admin);
    m_list->viewport()->setCursor(admin ? Qt::PointingHandCursor : Qt::ArrowCursor);
    refresh();
}

void StockPage::refresh()
{
    const QString q = m_search->text().trimmed().toLower();
    m_list->setUpdatesEnabled(false);
    m_list->clear();
    int count = 0;
    for (const Gel& g : m_store->gels()) {
        const StockItem s = m_store->stockFor(g.ref);
        if (m_filter == "stock" && !s.inStock) continue;
        if (m_filter == "pc1" && (!s.inStock || s.pc1 <= 0)) continue;
        if (m_filter == "pc2" && (!s.inStock || s.pc2 <= 0)) continue;
        if (m_filter == "rouleau" && (!s.inStock || s.rouleau <= 0)) continue;
        if (m_filter == "decoupe" && (!s.inStock || s.decoupe <= 0)) continue;
        if (!q.isEmpty() && !g.ref.toLower().contains(q) && !g.nom.toLower().contains(q)) continue;

        auto* it = new QListWidgetItem(m_list);
        it->setData(RefRole, g.ref);
        it->setData(NameRole, g.nom);
        it->setData(HexRole, g.hex);
        it->setData(InStockRole, s.inStock);
        it->setData(Pc1Role, s.pc1);
        it->setData(Pc2Role, s.pc2);
        it->setData(RouleauRole, s.rouleau);
        it->setData(DecoupeRole, s.decoupe);
        it->setData(AdminRole, m_admin);
        it->setToolTip(QString("LEE %1 — %2").arg(g.ref, g.nom));
        ++count;
    }
    m_list->setUpdatesEnabled(true);
    m_count->setText(QString("%1 gélatine(s) affichée(s)").arg(count));
}
