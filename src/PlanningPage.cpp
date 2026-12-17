#include "PlanningPage.h"
#include "DataStore.h"
#include "Theme.h"

#include <QComboBox>
#include <QDate>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFileInfo>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMimeData>
#include <QMouseEvent>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QStyle>
#include <QVBoxLayout>

namespace {
const QStringList kMonthNames = {"Janvier", "Février", "Mars", "Avril", "Mai", "Juin", "Juillet",
                                 "Août", "Septembre", "Octobre", "Novembre", "Décembre"};
const QStringList kDayNames = {"Lun", "Mar", "Mer", "Jeu", "Ven", "Sam", "Dim"};

QStringList pdfPathsFrom(const QMimeData* mime)
{
    QStringList out;
    if (!mime || !mime->hasUrls()) return out;
    for (const QUrl& u : mime->urls()) {
        if (!u.isLocalFile()) continue;
        const QString p = u.toLocalFile();
        if (QFileInfo(p).suffix().compare("pdf", Qt::CaseInsensitive) == 0) out << p;
    }
    return out;
}

void repolish(QWidget* w)
{
    w->style()->unpolish(w);
    w->style()->polish(w);
}

// Pastille d'événement cliquable, qui accepte aussi le dépôt de PDF
class EventChip : public QLabel {
public:
    EventChip(const PlanningEvent& evt, int pdfCount, bool admin, std::function<void()> onClick,
              std::function<void(const QStringList&)> onDrop)
        : m_onClick(std::move(onClick))
        , m_onDrop(std::move(onDrop))
        , m_type(evt.type)
    {
        setText((pdfCount > 0 ? QString("📎 ") : QString()) + evt.title);
        setCursor(Qt::PointingHandCursor);
        setAcceptDrops(admin);
        applyStyle(false);
        setMinimumWidth(10);
        setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
    }

protected:
    void mouseReleaseEvent(QMouseEvent* e) override
    {
        if (e->button() == Qt::LeftButton && rect().contains(e->pos()) && m_onClick) m_onClick();
    }
    void dragEnterEvent(QDragEnterEvent* e) override
    {
        if (!pdfPathsFrom(e->mimeData()).isEmpty()) {
            e->acceptProposedAction();
            applyStyle(true);
        }
    }
    void dragLeaveEvent(QDragLeaveEvent*) override { applyStyle(false); }
    void dropEvent(QDropEvent* e) override
    {
        applyStyle(false);
        const QStringList pdfs = pdfPathsFrom(e->mimeData());
        if (!pdfs.isEmpty() && m_onDrop) {
            e->acceptProposedAction();
            m_onDrop(pdfs);
        }
    }

private:
    void applyStyle(bool dropping)
    {
        setStyleSheet(QString("QLabel { background:%1; color:%2; border-radius:4px; padding:2px 5px; font-size:8.5pt; font-weight:600; %3 }")
                          .arg(Theme::typeColor(m_type).name(), Theme::typeTextColor(m_type).name(),
                               dropping ? "border:2px dashed white;" : "border:none;"));
    }

    std::function<void()> m_onClick;
    std::function<void(const QStringList&)> m_onDrop;
    QString m_type;
};

// Case d'un jour du calendrier
class DayCell : public QFrame {
public:
    DayCell(const QDate& date, bool admin, std::function<void(const QStringList&)> onClick)
        : m_onClick(std::move(onClick))
        , m_admin(admin)
        , m_today(date == QDate::currentDate())
    {
        setObjectName(m_today ? "dayToday" : "day");
        setMinimumSize(96, 84);
        setAcceptDrops(admin);
        if (admin) setCursor(Qt::PointingHandCursor);
        m_layout = new QVBoxLayout(this);
        m_layout->setContentsMargins(5, 4, 5, 4);
        m_layout->setSpacing(3);
        auto* head = new QHBoxLayout;
        auto* num = new QLabel(QString::number(date.day()));
        num->setStyleSheet(QString("font-weight:bold; color:%1;").arg(m_today ? "#e67e22" : "#95a5a6"));
        head->addWidget(num);
        head->addStretch();
        if (admin) {
            auto* plus = new QLabel("+");
            plus->setStyleSheet("color:#555; font-weight:bold;");
            head->addWidget(plus);
        }
        m_layout->addLayout(head);
    }

    void addChip(QWidget* chip) { m_layout->addWidget(chip); }
    void finish() { m_layout->addStretch(); }

protected:
    void mouseReleaseEvent(QMouseEvent* e) override
    {
        if (m_admin && e->button() == Qt::LeftButton && rect().contains(e->pos())) m_onClick({});
    }
    void dragEnterEvent(QDragEnterEvent* e) override
    {
        if (!pdfPathsFrom(e->mimeData()).isEmpty()) {
            e->acceptProposedAction();
            setObjectName("dayDrop");
            repolish(this);
        }
    }
    void dragLeaveEvent(QDragLeaveEvent*) override { resetStyle(); }
    void dropEvent(QDropEvent* e) override
    {
        resetStyle();
        const QStringList pdfs = pdfPathsFrom(e->mimeData());
        if (!pdfs.isEmpty()) {
            e->acceptProposedAction();
            m_onClick(pdfs);
        }
    }

private:
    void resetStyle()
    {
        setObjectName(m_today ? "dayToday" : "day");
        repolish(this);
    }

    std::function<void(const QStringList&)> m_onClick;
    QVBoxLayout* m_layout;
    bool m_admin;
    bool m_today;
};
} // namespace

PlanningPage::PlanningPage(DataStore* store, QWidget* parent)
    : QWidget(parent)
    , m_store(store)
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 18, 24, 12);

    auto* header = new QHBoxLayout;
    auto* title = new QLabel("Planning Saison 2026 / 2027");
    title->setStyleSheet("font-size: 18pt; font-weight: 800;");
    header->addWidget(title);
    header->addStretch();

    auto* legend = new QHBoxLayout;
    for (const QString& t : {"spectacle", "scolaire", "residence", "location", "maintenance"}) {
        auto* dot = new QLabel;
        dot->setFixedSize(12, 12);
        dot->setStyleSheet(QString("background:%1; border-radius:6px;").arg(Theme::typeColor(t).name()));
        auto* lbl = new QLabel(t == "maintenance" ? "Maint." : t == "location" ? "Loc" : Theme::typeLabel(t));
        lbl->setStyleSheet("color:#95a5a6;");
        legend->addWidget(dot);
        legend->addWidget(lbl);
        legend->addSpacing(8);
    }
    auto* pdfLegend = new QLabel("📎 = PDF joint");
    pdfLegend->setStyleSheet("color:#95a5a6;");
    legend->addWidget(pdfLegend);
    header->addLayout(legend);
    header->addSpacing(12);

    m_jump = new QComboBox;
    m_jump->addItem("Aller au mois…");
    for (int i = 0; i < 11; ++i) {
        const int m = (8 + i) % 12;
        m_jump->addItem(QString("%1 %2").arg(kMonthNames[m]).arg(2026 + (8 + i) / 12), i);
    }
    connect(m_jump, qOverload<int>(&QComboBox::activated), this, [this](int idx) {
        if (idx <= 0 || idx - 1 >= m_months.size()) return;
        m_scroll->verticalScrollBar()->setValue(m_months[idx - 1]->y() - 6);
        m_jump->setCurrentIndex(0);
    });
    header->addWidget(m_jump);

    m_importBtn = new QPushButton("📥 Importer un emploi du temps (PDF)");
    m_importBtn->setToolTip("Choisir un PDF d'emploi du temps : les dates et les spectacles sont lus "
                            "automatiquement puis ajoutés au calendrier après vérification.");
    m_importBtn->setStyleSheet("QPushButton { background-color:#2980b9; border:none; color:white; font-weight:bold; }"
                               "QPushButton:hover { background-color:#3498db; }");
    connect(m_importBtn, &QPushButton::clicked, this, &PlanningPage::importPdfRequested);
    header->addWidget(m_importBtn);

    m_addBtn = new QPushButton("➕ Ajouter un événement");
    m_addBtn->setObjectName("primary");
    connect(m_addBtn, &QPushButton::clicked, this, [this] {
        QDate d = QDate::currentDate();
        if (d < QDate(2026, 9, 1) || d > QDate(2027, 7, 31)) d = QDate(2026, 9, 1);
        emit newEventRequested(d.toString(Qt::ISODate), {});
    });
    header->addWidget(m_addBtn);
    layout->addLayout(header);

    m_hint = new QLabel("💡 Astuce Admin : « Importer un emploi du temps (PDF) » lit un planning PDF et remplit le calendrier tout seul. Cliquez sur un jour pour ajouter un événement, ou sur un événement pour le modifier, "
                        "le supprimer ou y joindre des PDF. Vous pouvez aussi glisser un PDF depuis l'Explorateur sur un jour "
                        "(nouvel événement) ou directement sur un événement existant.");
    m_hint->setWordWrap(true);
    m_hint->setStyleSheet("color:#95a5a6;");
    layout->addWidget(m_hint);

    m_scroll = new QScrollArea;
    m_scroll->setWidgetResizable(true);
    m_content = new QWidget;
    m_grid = new QGridLayout(m_content);
    m_grid->setSpacing(18);
    m_grid->setContentsMargins(0, 0, 8, 0);
    m_scroll->setWidget(m_content);
    layout->addWidget(m_scroll, 1);

    connect(store, &DataStore::eventsChanged, this, &PlanningPage::rebuild);
    connect(store, &DataStore::attachmentsChanged, this, &PlanningPage::rebuild);
    setAdmin(false);
}

void PlanningPage::setAdmin(bool admin)
{
    m_admin = admin;
    m_addBtn->setVisible(admin);
    m_importBtn->setVisible(admin);
    m_hint->setVisible(admin);
    rebuild();
}

void PlanningPage::rebuild()
{
    const int scrollPos = m_scroll->verticalScrollBar()->value();
    for (QWidget* w : m_months) w->deleteLater();
    m_months.clear();
    m_columns = 0;

    for (int i = 0; i < 11; ++i) {
        const int monthIndex = (8 + i) % 12;
        const int year = 2026 + (8 + i) / 12;

        auto* month = new QFrame;
        month->setObjectName("month");
        auto* ml = new QVBoxLayout(month);
        ml->setContentsMargins(12, 10, 12, 12);
        auto* title = new QLabel(QString("%1 %2").arg(kMonthNames[monthIndex]).arg(year));
        title->setStyleSheet("font-size: 14pt; font-weight: 800; color: #e67e22;");
        ml->addWidget(title);

        auto* grid = new QGridLayout;
        grid->setSpacing(4);
        for (int d = 0; d < 7; ++d) {
            auto* dn = new QLabel(kDayNames[d]);
            dn->setAlignment(Qt::AlignCenter);
            dn->setStyleSheet("color:#95a5a6; font-weight:bold;");
            grid->addWidget(dn, 0, d);
        }
        const QDate first(year, monthIndex + 1, 1);
        const int offset = first.dayOfWeek() - 1; // lundi = 0
        for (int day = 1; day <= first.daysInMonth(); ++day) {
            const QDate date(year, monthIndex + 1, day);
            const QString dateStr = date.toString(Qt::ISODate);
            auto* cell = new DayCell(date, m_admin, [this, dateStr](const QStringList& pdfs) {
                emit newEventRequested(dateStr, pdfs);
            });
            for (const PlanningEvent& evt : m_store->eventsOn(dateStr)) {
                const QStringList att = m_store->attachments(evt.id);
                const QString id = evt.id;
                auto* chip = new EventChip(
                    evt, att.size(), m_admin, [this, id] { emit eventOpened(id); },
                    [this, id](const QStringList& pdfs) {
                        int ok = 0;
                        for (const QString& p : pdfs) ok += m_store->attachPdf({id}, p) ? 1 : 0;
                        if (ok > 0) emit m_store->message(QString("📎 %1 PDF joint(s) à l'événement").arg(ok));
                    });
                QString tip = QString("%1 — %2").arg(evt.title, Theme::typeLabel(evt.type));
                for (const QString& f : att) tip += "\n📎 " + DataStore::displayName(f);
                chip->setToolTip(tip);
                cell->addChip(chip);
            }
            cell->finish();
            const int pos = offset + day - 1;
            grid->addWidget(cell, 1 + pos / 7, pos % 7);
        }
        for (int c = 0; c < 7; ++c) grid->setColumnStretch(c, 1);
        ml->addLayout(grid);
        m_months.append(month);
    }
    relayoutMonths();
    m_content->adjustSize();
    m_scroll->verticalScrollBar()->setValue(scrollPos);
}

void PlanningPage::relayoutMonths()
{
    const int cols = width() >= 1500 ? 2 : 1;
    if (cols == m_columns) return;
    m_columns = cols;
    for (QWidget* w : m_months) m_grid->removeWidget(w);
    for (int i = 0; i < m_months.size(); ++i) m_grid->addWidget(m_months[i], i / cols, i % cols);
    m_grid->setRowStretch(m_months.size(), 1);
}

void PlanningPage::resizeEvent(QResizeEvent* e)
{
    QWidget::resizeEvent(e);
    relayoutMonths();
}
