#pragma once
#include "Data.h"
#include <QObject>
#include <QMap>
#include <QJsonObject>
#include <QJsonValue>
#include <QTimer>

class QNetworkAccessManager;
class QNetworkReply;

// Données de l'application : stock, planning et PDF joints.
// - Sauvegarde locale (JSON dans le dossier de données de l'utilisateur)
// - Synchronisation avec le même Firebase Firestore que la version web
// - Les PDF sont copiés dans le dossier local "pdfs" et rattachés aux événements
class DataStore : public QObject {
    Q_OBJECT
public:
    explicit DataStore(QObject* parent = nullptr);

    void start();

    // Stock
    const std::vector<Gel>& gels() const;
    StockItem stockFor(const QString& ref) const;
    void setStock(const QString& ref, const StockItem& item);

    // Planning
    const QList<PlanningEvent>& events() const { return m_events; }
    QList<PlanningEvent> eventsOn(const QString& date) const;
    const PlanningEvent* findEvent(const QString& id) const;
    // Crée un événement (ou un par jour si endDate > startDate). Retourne les ids créés.
    QStringList addEvents(const QString& title, const QString& startDate, const QString& endDate, const QString& type);
    // Ajoute plusieurs événements d'un coup (import PDF) : une seule synchro Firebase. Retourne les ids.
    QStringList importEvents(const QList<PlanningEvent>& evts);
    void updateEvent(const PlanningEvent& evt);
    void deleteEvent(const QString& id);

    // PDF joints
    QStringList attachments(const QString& eventId) const;   // noms de fichiers stockés
    bool attachPdf(const QStringList& eventIds, const QString& sourcePath);
    void detachPdf(const QString& eventId, const QString& storedName);
    QString pdfPath(const QString& storedName) const;
    static QString displayName(const QString& storedName);
    QString dataDir() const { return m_dataDir; }

    bool isOnline() const { return m_online; }
    QString statusText() const { return m_statusText; }

signals:
    void stockChanged();
    void eventsChanged();
    void attachmentsChanged();
    void statusChanged(bool online, const QString& text);
    void message(const QString& text);

private:
    void loadLocal();
    void saveStockLocal() const;
    void saveEventsLocal() const;
    void saveAttachmentsLocal() const;
    void buildDefaultStock();
    static StockItem normalize(const QJsonObject& raw);

    // Firestore (API REST)
    void fetchRemote();
    void pushStock();
    void pushEvents();
    void onStockFetched(QNetworkReply* reply);
    void onEventsFetched(QNetworkReply* reply);
    QString docUrl(const QString& docName) const;
    void patchDocument(const QString& docName, const QJsonObject& fields, const QString& okMsg, const QString& failMsg, int* pending);
    void setStatus(bool online, const QString& text);

    static QJsonValue toFirestore(const QJsonValue& v);
    static QJsonValue fromFirestore(const QJsonObject& v);

    QString m_dataDir;
    QMap<QString, StockItem> m_stock;
    QList<PlanningEvent> m_events;
    QMap<QString, QStringList> m_attachments;

    QNetworkAccessManager* m_net = nullptr;
    QTimer m_pollTimer;
    bool m_online = false;
    QString m_statusText;
    bool m_offline = false; // CHAUNY_OFFLINE=1 : aucune synchro Firebase (tests)
    int m_pendingStockWrites = 0;
    int m_pendingEventWrites = 0;
    int m_idCounter = 0;
};
