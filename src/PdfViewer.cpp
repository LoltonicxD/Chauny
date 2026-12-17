#include "PdfViewer.h"

#include <QDesktopServices>
#include <QFileInfo>
#include <QMessageBox>
#include <QUrl>
#include <QWidget>

#ifdef CHAUNY_HAS_QTPDF
#include <QAction>
#include <QLabel>
#include <QMainWindow>
#include <QPdfDocument>
#include <QPdfPageNavigator>
#include <QPdfView>
#include <QToolBar>

namespace {
class PdfWindow : public QMainWindow {
public:
    PdfWindow(const QString& path, const QString& title, QWidget* parent)
        : QMainWindow(parent)
        , m_path(path)
    {
        setAttribute(Qt::WA_DeleteOnClose);
        setWindowTitle("📄 " + title);
        resize(900, 1000);

        m_doc = new QPdfDocument(this);
        m_view = new QPdfView(this);
        m_view->setDocument(m_doc);
        m_view->setPageMode(QPdfView::PageMode::MultiPage);
        m_view->setZoomMode(QPdfView::ZoomMode::FitToWidth);
        m_view->setStyleSheet("background:#3a3a3a;");
        setCentralWidget(m_view);

        auto* tb = addToolBar("PDF");
        tb->setMovable(false);
        auto* prev = tb->addAction("◀ Page préc.");
        auto* next = tb->addAction("Page suiv. ▶");
        m_page = new QLabel;
        m_page->setStyleSheet("padding: 0 10px;");
        tb->addWidget(m_page);
        tb->addSeparator();
        auto* zoomOut = tb->addAction("➖ Zoom");
        auto* zoomIn = tb->addAction("➕ Zoom");
        auto* fit = tb->addAction("↔ Largeur");
        auto* fitPage = tb->addAction("⬜ Page entière");
        tb->addSeparator();
        auto* external = tb->addAction("Ouvrir avec le lecteur PDF du PC");

        auto* nav = m_view->pageNavigator();
        connect(prev, &QAction::triggered, this, [nav] {
            if (nav->currentPage() > 0) nav->jump(nav->currentPage() - 1, {}, nav->currentZoom());
        });
        connect(next, &QAction::triggered, this, [this, nav] {
            if (nav->currentPage() < m_doc->pageCount() - 1) nav->jump(nav->currentPage() + 1, {}, nav->currentZoom());
        });
        connect(nav, &QPdfPageNavigator::currentPageChanged, this, &PdfWindow::updatePage);
        connect(zoomIn, &QAction::triggered, this, [this] { setZoom(m_view->zoomFactor() * 1.2); });
        connect(zoomOut, &QAction::triggered, this, [this] { setZoom(m_view->zoomFactor() / 1.2); });
        connect(fit, &QAction::triggered, this, [this] { m_view->setZoomMode(QPdfView::ZoomMode::FitToWidth); });
        connect(fitPage, &QAction::triggered, this, [this] { m_view->setZoomMode(QPdfView::ZoomMode::FitInView); });
        connect(external, &QAction::triggered, this, [this] { QDesktopServices::openUrl(QUrl::fromLocalFile(m_path)); });

        m_doc->load(path);
        updatePage();
    }

private:
    void setZoom(qreal z)
    {
        m_view->setZoomMode(QPdfView::ZoomMode::Custom);
        m_view->setZoomFactor(qBound(0.1, z, 8.0));
    }
    void updatePage()
    {
        m_page->setText(QString("Page %1 / %2").arg(m_view->pageNavigator()->currentPage() + 1).arg(m_doc->pageCount()));
    }

    QString m_path;
    QPdfDocument* m_doc;
    QPdfView* m_view;
    QLabel* m_page;
};
} // namespace
#endif

void PdfViewer::open(const QString& path, const QString& title, QWidget* parent)
{
    if (!QFileInfo::exists(path)) {
        QMessageBox::warning(parent, "PDF introuvable", "Le fichier PDF est introuvable :\n" + path);
        return;
    }
#ifdef CHAUNY_HAS_QTPDF
    auto* w = new PdfWindow(path, title, parent ? parent->window() : nullptr);
    w->setWindowFlag(Qt::Window);
    w->show();
#else
    Q_UNUSED(title);
    if (!QDesktopServices::openUrl(QUrl::fromLocalFile(path)))
        QMessageBox::warning(parent, "PDF", "Impossible d'ouvrir le PDF avec le lecteur du système.");
#endif
}
