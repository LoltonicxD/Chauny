#include "DataStore.h"
#include "SeedData.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QStandardPaths>
#include <QUrlQuery>
#include <QRegularExpression>

namespace {
// Même projet Firebase que la version web (clé publique Web API).
const char* kProjectId = "chauny-f8726";
const char* kApiKey = "AIzaSyB0izOoy2AmV_X4i9H2ZnXOnRwhHCy9nNA";
const char* kCollection = "regie_chauny";
const char* kStockDoc = "stock_gelatines";
const char* kPlanningDoc = "planning_saison_26_27";
const int kPollMs = 20000;

QJsonObject stockItemToJson(const StockItem& s)
{
    return QJsonObject{{"inStock", s.inStock}, {"pc1", s.pc1}, {"pc2", s.pc2},
                       {"rouleau", s.rouleau}, {"decoupe", s.decoupe}};
}

QJsonObject eventToJson(const PlanningEvent& e)
{
    return QJsonObject{{"id", e.id}, {"date", e.date}, {"title", e.title}, {"type", e.type}};
}

PlanningEvent eventFromJson(const QJsonObject& o)
{
    return PlanningEvent{o.value("id").toString(), o.value("date").toString(),
                         o.value("title").toString(), o.value("type").toString("spectacle")};
}

int toInt(const QJsonValue& v)
{
    if (v.isDouble()) return std::max(0, v.toInt());
    if (v.isString()) return std::max(0, v.toString().toInt());
    return 0;
}

bool writeJson(const QString& path, const QJsonDocument& doc)
{
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) return false;
    f.write(doc.toJson(QJsonDocument::Indented));
    return true;
}

QJsonDocument readJson(const QString& path)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    return QJsonDocument::fromJson(f.readAll());
}
} // namespace

DataStore::DataStore(QObject* parent)
    : QObject(parent)
{
    m_dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(m_dataDir);
    QDir().mkpath(m_dataDir + "/pdfs");
    m_net = new QNetworkAccessManager(this);
    m_pollTimer.setInterval(kPollMs);
    connect(&m_pollTimer, &QTimer::timeout, this, &DataStore::fetchRemote);
}

void DataStore::start()
{
    loadLocal();
    emit stockChanged();
    emit eventsChanged();
    emit attachmentsChanged();
    m_offline = qEnvironmentVariableIsSet("CHAUNY_OFFLINE");
    if (m_offline) {
        setStatus(false, "Mode Local (synchro désactivée)");
        return;
    }
    setStatus(false, "Connexion Firebase...");
    fetchRemote();
    m_pollTimer.start();
}

const std::vector<Gel>& DataStore::gels() const { return Seed::gels(); }

StockItem DataStore::stockFor(const QString& ref) const { return m_stock.value(ref); }

// ---------------------------------------------------------------------------
// Sauvegarde locale
// ---------------------------------------------------------------------------
void DataStore::buildDefaultStock()
{
    m_stock.clear();
    const QStringList& init = Seed::initialStockRefs();
    for (const Gel& g : Seed::gels()) {
        const bool in = init.contains(g.ref) || init.contains(QString::number(g.ref.toInt()));
        StockItem s;
        s.inStock = in;
        s.pc1 = in ? 1 : 0;
        m_stock.insert(g.ref, s);
    }
}

StockItem DataStore::normalize(const QJsonObject& raw)
{
    StockItem s;
    if (raw.isEmpty()) return s;
    s.inStock = raw.value("inStock").toBool();
    // Rétrocompatibilité avec l'ancien format { inStock, qty }
    if (!raw.contains("pc1") && !raw.contains("pc2")) {
        const int legacy = toInt(raw.value("qty"));
        s.pc1 = s.inStock ? (legacy > 0 ? legacy : 1) : 0;
        return s;
    }
    s.pc1 = toInt(raw.value("pc1"));
    s.pc2 = toInt(raw.value("pc2"));
    s.rouleau = toInt(raw.value("rouleau"));
    s.decoupe = toInt(raw.value("decoupe"));
    return s;
}

void DataStore::loadLocal()
{
    const QJsonDocument stockDoc = readJson(m_dataDir + "/stock.json");
    if (stockDoc.isObject()) {
        const QJsonObject o = stockDoc.object();
        for (const Gel& g : Seed::gels())
            m_stock.insert(g.ref, normalize(o.value(g.ref).toObject()));
    } else {
        buildDefaultStock();
    }

    const QJsonDocument evDoc = readJson(m_dataDir + "/planning.json");
    m_events.clear();
    if (evDoc.isArray()) {
        for (const QJsonValue& v : evDoc.array())
            m_events.append(eventFromJson(v.toObject()));
    } else {
        m_events = Seed::defaultEvents();
    }

    const QJsonDocument attDoc = readJson(m_dataDir + "/pieces_jointes.json");
    m_attachments.clear();
    const QJsonObject att = attDoc.object();
    for (auto it = att.begin(); it != att.end(); ++it) {
        QStringList files;
        for (const QJsonValue& v : it.value().toArray()) {
            if (QFile::exists(pdfPath(v.toString()))) files << v.toString();
        }
        if (!files.isEmpty()) m_attachments.insert(it.key(), files);
    }
}

void DataStore::saveStockLocal() const
{
    QJsonObject o;
    for (auto it = m_stock.begin(); it != m_stock.end(); ++it) o.insert(it.key(), stockItemToJson(it.value()));
    writeJson(m_dataDir + "/stock.json", QJsonDocument(o));
}

void DataStore::saveEventsLocal() const
{
    QJsonArray a;
    for (const PlanningEvent& e : m_events) a.append(eventToJson(e));
    writeJson(m_dataDir + "/planning.json", QJsonDocument(a));
}

void DataStore::saveAttachmentsLocal() const
{
    QJsonObject o;
    for (auto it = m_attachments.begin(); it != m_attachments.end(); ++it)
        o.insert(it.key(), QJsonArray::fromStringList(it.value()));
    writeJson(m_dataDir + "/pieces_jointes.json", QJsonDocument(o));
}

// ---------------------------------------------------------------------------
// Stock
// ---------------------------------------------------------------------------
void DataStore::setStock(const QString& ref, const StockItem& item)
{
    m_stock[ref] = item;
    saveStockLocal();
    emit stockChanged();
    pushStock();
}

// ---------------------------------------------------------------------------
// Planning
// ---------------------------------------------------------------------------
QList<PlanningEvent> DataStore::eventsOn(const QString& date) const
{
    QList<PlanningEvent> out;
    for (const PlanningEvent& e : m_events)
        if (e.date == date) out.append(e);
    return out;
}

const PlanningEvent* DataStore::findEvent(const QString& id) const
{
    for (const PlanningEvent& e : m_events)
        if (e.id == id) return &e;
    return nullptr;
}

QStringList DataStore::addEvents(const QString& title, const QString& startDate, const QString& endDate, const QString& type)
{
    QStringList ids;
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    const QDate start = QDate::fromString(startDate, Qt::ISODate);
    const QDate end = QDate::fromString(endDate, Qt::ISODate);
    if (end.isValid() && end > start) {
        int safety = 0;
        for (QDate d = start; d <= end && safety < 60; d = d.addDays(1), ++safety) {
            const QString id = QString("evt-%1-%2").arg(now).arg(safety);
            m_events.append({id, d.toString(Qt::ISODate), title, type});
            ids << id;
        }
    } else {
        const QString id = QString("evt-%1").arg(now + (m_idCounter++));
        m_events.append({id, startDate, title, type});
        ids << id;
    }
    saveEventsLocal();
    emit eventsChanged();
    pushEvents();
    return ids;
}

QStringList DataStore::importEvents(const QList<PlanningEvent>& evts)
{
    QStringList ids;
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    int n = 0;
    for (PlanningEvent e : evts) {
        e.id = QString("evt-pdf-%1-%2").arg(now).arg(n++);
        m_events.append(e);
        ids << e.id;
    }
    if (ids.isEmpty()) return ids;
    saveEventsLocal();
    emit eventsChanged();
    pushEvents();
    return ids;
}

void DataStore::updateEvent(const PlanningEvent& evt)
{
    for (PlanningEvent& e : m_events) {
        if (e.id == evt.id) {
            e = evt;
            break;
        }
    }
    saveEventsLocal();
    emit eventsChanged();
    pushEvents();
}

void DataStore::deleteEvent(const QString& id)
{
    for (const QString& f : attachments(id)) detachPdf(id, f);
    m_events.erase(std::remove_if(m_events.begin(), m_events.end(),
                                  [&](const PlanningEvent& e) { return e.id == id; }),
                   m_events.end());
    saveEventsLocal();
    emit eventsChanged();
    pushEvents();
}

// ---------------------------------------------------------------------------
// PDF joints
// ---------------------------------------------------------------------------
QStringList DataStore::attachments(const QString& eventId) const { return m_attachments.value(eventId); }

QString DataStore::pdfPath(const QString& storedName) const { return m_dataDir + "/pdfs/" + storedName; }

QString DataStore::displayName(const QString& storedName)
{
    const int idx = storedName.indexOf('_');
    return idx >= 0 ? storedName.mid(idx + 1) : storedName;
}

bool DataStore::attachPdf(const QStringList& eventIds, const QString& sourcePath)
{
    if (eventIds.isEmpty()) return false;
    QFileInfo info(sourcePath);
    if (!info.exists() || info.suffix().compare("pdf", Qt::CaseInsensitive) != 0) {
        emit message("⚠️ Ce fichier n'est pas un PDF : " + info.fileName());
        return false;
    }
    QString safeName = info.fileName();
    safeName.replace(QRegularExpression(R"([\\/:*?"<>|])"), "_");
    const QString stored = QString("%1_%2").arg(QDateTime::currentMSecsSinceEpoch() + (m_idCounter++)).arg(safeName);
    if (!QFile::copy(sourcePath, pdfPath(stored))) {
        emit message("⚠️ Impossible de copier le PDF : " + info.fileName());
        return false;
    }
    for (const QString& id : eventIds) m_attachments[id].append(stored);
    saveAttachmentsLocal();
    emit attachmentsChanged();
    return true;
}

void DataStore::detachPdf(const QString& eventId, const QString& storedName)
{
    m_attachments[eventId].removeAll(storedName);
    if (m_attachments[eventId].isEmpty()) m_attachments.remove(eventId);
    // Supprime le fichier s'il n'est plus rattaché à aucun événement
    bool stillUsed = false;
    for (const QStringList& l : std::as_const(m_attachments))
        if (l.contains(storedName)) { stillUsed = true; break; }
    if (!stillUsed) QFile::remove(pdfPath(storedName));
    saveAttachmentsLocal();
    emit attachmentsChanged();
}

// ---------------------------------------------------------------------------
// Firestore (REST)
// ---------------------------------------------------------------------------
QString DataStore::docUrl(const QString& docName) const
{
    return QString("https://firestore.googleapis.com/v1/projects/%1/databases/(default)/documents/%2/%3?key=%4")
        .arg(kProjectId, kCollection, docName, kApiKey);
}

void DataStore::setStatus(bool online, const QString& text)
{
    m_online = online;
    m_statusText = text;
    emit statusChanged(online, text);
}

QJsonValue DataStore::toFirestore(const QJsonValue& v)
{
    switch (v.type()) {
    case QJsonValue::Bool: return QJsonObject{{"booleanValue", v.toBool()}};
    case QJsonValue::Double: {
        const double d = v.toDouble();
        if (d == static_cast<qint64>(d)) return QJsonObject{{"integerValue", QString::number(static_cast<qint64>(d))}};
        return QJsonObject{{"doubleValue", d}};
    }
    case QJsonValue::String: return QJsonObject{{"stringValue", v.toString()}};
    case QJsonValue::Array: {
        QJsonArray values;
        for (const QJsonValue& x : v.toArray()) values.append(toFirestore(x));
        return QJsonObject{{"arrayValue", QJsonObject{{"values", values}}}};
    }
    case QJsonValue::Object: {
        QJsonObject fields;
        const QJsonObject o = v.toObject();
        for (auto it = o.begin(); it != o.end(); ++it) fields.insert(it.key(), toFirestore(it.value()));
        return QJsonObject{{"mapValue", QJsonObject{{"fields", fields}}}};
    }
    default: return QJsonObject{{"nullValue", QJsonValue::Null}};
    }
}

QJsonValue DataStore::fromFirestore(const QJsonObject& v)
{
    if (v.contains("stringValue")) return v.value("stringValue").toString();
    if (v.contains("booleanValue")) return v.value("booleanValue").toBool();
    if (v.contains("integerValue")) return v.value("integerValue").toString().toLongLong();
    if (v.contains("doubleValue")) return v.value("doubleValue").toDouble();
    if (v.contains("timestampValue")) return v.value("timestampValue").toString();
    if (v.contains("arrayValue")) {
        QJsonArray out;
        for (const QJsonValue& x : v.value("arrayValue").toObject().value("values").toArray())
            out.append(fromFirestore(x.toObject()));
        return out;
    }
    if (v.contains("mapValue")) {
        QJsonObject out;
        const QJsonObject fields = v.value("mapValue").toObject().value("fields").toObject();
        for (auto it = fields.begin(); it != fields.end(); ++it) out.insert(it.key(), fromFirestore(it.value().toObject()));
        return out;
    }
    return QJsonValue::Null;
}

void DataStore::fetchRemote()
{
    if (m_offline) return;
    QNetworkReply* r1 = m_net->get(QNetworkRequest(QUrl(docUrl(kStockDoc))));
    connect(r1, &QNetworkReply::finished, this, [this, r1] { onStockFetched(r1); });
    QNetworkReply* r2 = m_net->get(QNetworkRequest(QUrl(docUrl(kPlanningDoc))));
    connect(r2, &QNetworkReply::finished, this, [this, r2] { onEventsFetched(r2); });
}

void DataStore::onStockFetched(QNetworkReply* reply)
{
    reply->deleteLater();
    const int code = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    if (code == 404) { // document absent : on l'initialise avec les données locales
        setStatus(true, "Firebase Chauny (En ligne)");
        pushStock();
        return;
    }
    if (reply->error() != QNetworkReply::NoError) {
        setStatus(false, code == 403 ? "Mode Local (Règles Firestore à vérifier)" : "Mode Local (hors ligne)");
        return;
    }
    setStatus(true, "Firebase Chauny (En ligne)");
    if (m_pendingStockWrites > 0) return; // une écriture locale est en cours : on ne l'écrase pas

    const QJsonObject doc = QJsonDocument::fromJson(reply->readAll()).object();
    const QJsonObject fields = doc.value("fields").toObject();
    if (!fields.contains("items")) { pushStock(); return; }
    const QJsonObject items = fromFirestore(fields.value("items").toObject()).toObject();

    QMap<QString, StockItem> merged;
    for (const Gel& g : Seed::gels())
        merged.insert(g.ref, normalize(items.value(g.ref).toObject()));

    bool changed = merged.size() != m_stock.size();
    if (!changed) {
        for (auto it = merged.begin(); it != merged.end(); ++it) {
            const StockItem& a = it.value();
            const StockItem b = m_stock.value(it.key());
            if (a.inStock != b.inStock || a.pc1 != b.pc1 || a.pc2 != b.pc2 || a.rouleau != b.rouleau || a.decoupe != b.decoupe) {
                changed = true;
                break;
            }
        }
    }
    if (changed) {
        m_stock = merged;
        saveStockLocal();
        emit stockChanged();
    }
}

void DataStore::onEventsFetched(QNetworkReply* reply)
{
    reply->deleteLater();
    const int code = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    if (code == 404) { pushEvents(); return; }
    if (reply->error() != QNetworkReply::NoError) return;
    if (m_pendingEventWrites > 0) return;

    const QJsonObject doc = QJsonDocument::fromJson(reply->readAll()).object();
    const QJsonObject fields = doc.value("fields").toObject();
    if (!fields.contains("events")) { pushEvents(); return; }
    const QJsonArray arr = fromFirestore(fields.value("events").toObject()).toArray();

    QList<PlanningEvent> remote;
    for (const QJsonValue& v : arr) remote.append(eventFromJson(v.toObject()));

    bool changed = remote.size() != m_events.size();
    for (int i = 0; !changed && i < remote.size(); ++i) {
        const PlanningEvent& a = remote[i];
        const PlanningEvent& b = m_events[i];
        changed = a.id != b.id || a.date != b.date || a.title != b.title || a.type != b.type;
    }
    if (changed) {
        m_events = remote;
        saveEventsLocal();
        emit eventsChanged();
    }
}

void DataStore::patchDocument(const QString& docName, const QJsonObject& fields, const QString& okMsg, const QString& failMsg, int* pending)
{
    if (m_offline) {
        emit message("✅ Enregistré en local");
        return;
    }
    QNetworkRequest req{QUrl(docUrl(docName))};
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    const QByteArray body = QJsonDocument(QJsonObject{{"fields", fields}}).toJson(QJsonDocument::Compact);
    ++(*pending);
    QNetworkReply* reply = m_net->sendCustomRequest(req, "PATCH", body);
    connect(reply, &QNetworkReply::finished, this, [this, reply, okMsg, failMsg, pending] {
        reply->deleteLater();
        --(*pending);
        if (reply->error() == QNetworkReply::NoError) {
            setStatus(true, "Firebase Chauny (En ligne)");
            if (!okMsg.isEmpty()) emit message(okMsg);
        } else {
            setStatus(false, "Mode Local (Règles Firestore à vérifier)");
            if (!failMsg.isEmpty()) emit message(failMsg);
        }
    });
}

void DataStore::pushStock()
{
    QJsonObject items;
    for (auto it = m_stock.begin(); it != m_stock.end(); ++it) items.insert(it.key(), stockItemToJson(it.value()));
    QJsonObject fields;
    fields.insert("items", toFirestore(items));
    fields.insert("updatedAt", toFirestore(QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs)));
    fields.insert("updatedBy", toFirestore(QString("Administrateur (application PC)")));
    patchDocument(kStockDoc, fields, "✅ Stock enregistré sur Firebase !",
                  "⚠️ Sauvegardé en local (vérifiez les règles Firestore)", &m_pendingStockWrites);
}

void DataStore::pushEvents()
{
    QJsonArray arr;
    for (const PlanningEvent& e : m_events) arr.append(eventToJson(e));
    QJsonObject fields;
    fields.insert("events", toFirestore(arr));
    fields.insert("updatedAt", toFirestore(QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs)));
    fields.insert("updatedBy", toFirestore(QString("Administrateur (application PC)")));
    patchDocument(kPlanningDoc, fields, "✅ Planning 2026/2027 mis à jour sur Firebase !",
                  "⚠️ Planning sauvegardé en local.", &m_pendingEventWrites);
}
