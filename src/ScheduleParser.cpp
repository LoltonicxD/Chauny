#include "ScheduleParser.h"

#include <QRegularExpression>
#include <QSet>

namespace {
const QString kMonths =
    "janvier|janv|jan|fevrier|fevr|fev|mars|avril|avr|mai|juin|juillet|juil|aout|septembre|sept|sep|octobre|oct|novembre|nov|decembre|dec";
const QString kWeekdays = "lundi|mardi|mercredi|jeudi|vendredi|samedi|dimanche|lun|mar|mer|jeu|ven|sam|dim";

int monthFromName(const QString& n)
{
    static const QList<QPair<QString, int>> map = {
        {"jan", 1}, {"fev", 2}, {"mars", 3}, {"avr", 4}, {"mai", 5}, {"juin", 6},
        {"juil", 7}, {"aout", 8}, {"sep", 9}, {"oct", 10}, {"nov", 11}, {"dec", 12}};
    for (const auto& p : map)
        if (n.startsWith(p.first)) return p.second;
    return 0;
}

struct Found {
    int start, end;   // position dans la ligne
    QDate from, to;   // to == from si un seul jour
};

int fixYear(int y, int month, int seasonStart)
{
    if (y <= 0) return month >= 8 ? seasonStart : seasonStart + 1;
    if (y < 100) return 2000 + y;
    return y;
}

QList<Found> findDates(const QString& low, int seasonStart)
{
    QList<Found> out;
    auto overlaps = [&](int s, int e) {
        for (const Found& f : out)
            if (s < f.end && e > f.start) return true;
        return false;
    };
    auto add = [&](int s, int e, QDate a, QDate b) {
        if (!a.isValid() || !b.isValid() || b < a || a.daysTo(b) > 62 || overlaps(s, e)) return;
        out.append({s, e, a, b});
    };

    // Plage texte : « du 2 au 4 juin 2027 », « 2-4 juin », « 2 et 3 juin »
    static const QRegularExpression rangeText(
        QString(R"(\b(?:du\s+)?(?:(?:%1)\.?\s+)?(\d{1,2})(?:er)?\s*(au|a|-|–|et|&)\s*(?:(?:%1)\.?\s+)?(\d{1,2})(?:er)?\s+(%2)\.?(?:\s+(20\d\d))?\b)")
            .arg(kWeekdays, kMonths));
    for (auto it = rangeText.globalMatch(low); it.hasNext();) {
        const auto m = it.next();
        const int mo = monthFromName(m.captured(4));
        const int y = fixYear(m.captured(5).toInt(), mo, seasonStart);
        add(m.capturedStart(), m.capturedEnd(), QDate(y, mo, m.captured(1).toInt()), QDate(y, mo, m.captured(3).toInt()));
    }
    // Date texte : « mardi 12 janvier 2027 », « 12 janv. »
    static const QRegularExpression dateText(
        QString(R"(\b(?:(?:le|du)\s+)?(?:(?:%1)\.?\s+)?(\d{1,2})(?:er)?\s+(%2)\.?(?:\s+(20\d\d))?\b)").arg(kWeekdays, kMonths));
    for (auto it = dateText.globalMatch(low); it.hasNext();) {
        const auto m = it.next();
        const int mo = monthFromName(m.captured(2));
        const int y = fixYear(m.captured(3).toInt(), mo, seasonStart);
        const QDate d(y, mo, m.captured(1).toInt());
        add(m.capturedStart(), m.capturedEnd(), d, d);
    }
    // ISO : 2027-01-12
    static const QRegularExpression iso(R"(\b(20\d\d)-(\d{1,2})-(\d{1,2})\b)");
    for (auto it = iso.globalMatch(low); it.hasNext();) {
        const auto m = it.next();
        const QDate d(m.captured(1).toInt(), m.captured(2).toInt(), m.captured(3).toInt());
        add(m.capturedStart(), m.capturedEnd(), d, d);
    }
    // Numérique : 12/01/2027, 12/01/27, 12/01, 12.01.2027 (précédé éventuellement du jour)
    static const QRegularExpression num(
        QString(R"((?<![\d/.])(?:\b(?:le|du)\s+)?(?:(?:%1)\.?\s+)?(\d{1,2})[/.](\d{1,2})(?:[/.](\d{4}|\d{2}))?(?![\d/.]*\d))").arg(kWeekdays));
    for (auto it = num.globalMatch(low); it.hasNext();) {
        const auto m = it.next();
        const int mo = m.captured(2).toInt();
        const int y = fixYear(m.captured(3).toInt(), mo, seasonStart);
        const QDate d(y, mo, m.captured(1).toInt());
        add(m.capturedStart(), m.capturedEnd(), d, d);
    }
    std::sort(out.begin(), out.end(), [](const Found& a, const Found& b) { return a.start < b.start; });

    // Deux dates séparées par « au » / « - » : une plage
    QList<Found> merged;
    static const QRegularExpression joiner(R"(^\s*(au|a|-|–|>|jusqu'au|jusqu au)\s*$)");
    for (int i = 0; i < out.size(); ++i) {
        if (i + 1 < out.size() && out[i].from == out[i].to && out[i + 1].from == out[i + 1].to &&
            joiner.match(low.mid(out[i].end, out[i + 1].start - out[i].end)).hasMatch() &&
            out[i].from < out[i + 1].from && out[i].from.daysTo(out[i + 1].from) <= 62) {
            merged.append({out[i].start, out[i + 1].end, out[i].from, out[i + 1].from});
            ++i;
        } else {
            merged.append(out[i]);
        }
    }
    return merged;
}

// Nettoie un morceau de texte pour en faire un titre
QString cleanTitle(QString s)
{
    static const QRegularExpression times(R"((?:\b(?:à|a|de|dès|des)\s+)?\b\d{1,2}\s*[h:]\s*\d{0,2}\b(\s*(-|–|a|à)\s*\d{1,2}\s*[h:]\s*\d{0,2}\b)?)",
                                          QRegularExpression::CaseInsensitiveOption | QRegularExpression::UseUnicodePropertiesOption);
    static const QRegularExpression lead(R"(^[\s\-–—:;,|.•*/()]+|[\s\-–—:;,|•*/(]+$)");
    static const QRegularExpression connectors(R"(^(du|au|et)\s+)", QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression spaces(R"(\s{2,})");
    s.replace(times, " ");
    s = s.trimmed();
    for (int i = 0; i < 3; ++i) {
        s.remove(lead);
        s.remove(connectors);
    }
    // Catégorie écrite à côté du titre : « Chorus (location) », « Le Loup Scolaire »
    static const QRegularExpression typeSuffix(
        R"(\s*[\(\[]?\b(?:s[eé]ance\s+)?(spectacle|scolaire|location|r[eé]sidence|maintenance|loc|maint)\b\.?[\)\]]?\s*$)",
        QRegularExpression::CaseInsensitiveOption);
    s.replace(spaces, " ");
    const QString withoutType = QString(s).remove(typeSuffix).trimmed();
    if (withoutType.contains(QRegularExpression(R"(\p{L}{2,})"))) s = withoutType;
    // Parenthèse ouverte et jamais fermée en fin de titre
    const int open = s.lastIndexOf('(');
    if (open > 0 && s.indexOf(')', open) < 0) s = s.left(open);
    s.remove(lead);
    return s.trimmed();
}

bool isOnlyTypeWord(const QString& cell)
{
    static const QRegularExpression re(
        R"(^\s*(spectacle|scolaire|residence|location|loc|maintenance|maint|technique|tout public|jeune public|seance scolaire)\s*\.?\s*$)");
    return re.match(ScheduleParser::foldAccents(cell)).hasMatch();
}

// Retire les dates et découpe les colonnes (« | » ou gros espaces) pour garder le titre
QString titleFromLine(const QString& line, const QList<Found>& dates)
{
    QString rest = line;
    for (int i = dates.size() - 1; i >= 0; --i) rest.replace(dates[i].start, dates[i].end - dates[i].start, " | ");
    static const QRegularExpression cols(R"(\s*\|\s*|\t+|\s{3,})");
    QStringList keep;
    for (const QString& cell : rest.split(cols, Qt::SkipEmptyParts)) {
        if (isOnlyTypeWord(cell)) continue;
        const QString c = cleanTitle(cell);
        if (c.isEmpty() || !c.contains(QRegularExpression(R"(\p{L})"))) continue;
        keep << c;
    }
    return keep.join(" - ");
}
} // namespace

QString ScheduleParser::foldAccents(const QString& s)
{
    QString out;
    out.reserve(s.size());
    for (const QChar c : s) {
        const QString d = QString(c).normalized(QString::NormalizationForm_D);
        out.append(d.isEmpty() ? c : d.at(0).toLower());
    }
    return out;
}

QString ScheduleParser::compareKey(const QString& s)
{
    QString k = foldAccents(s);
    k.replace(QChar(0x0153), "oe").replace(QChar(0x00E6), "ae");
    k.remove(QRegularExpression(R"([^a-z0-9])"));
    return k;
}

QString ScheduleParser::guessType(const QString& text)
{
    const QString t = foldAccents(text);
    auto has = [&](const char* re) { return QRegularExpression(re).match(t).hasMatch(); };
    if (has(R"(maintenance|\bmaint\b|montage|demontage|installation|remise en place|salle a plat|entretien|nettoyage|\btechnique\b)")) return "maintenance";
    if (has(R"(scolaire|\becoles?\b|college|lycee|maternelle|primaire|eleves|\bclasses?\b)")) return "scolaire";
    if (has(R"(residence)")) return "residence";
    if (has(R"(location|\bloc\b|privatisation)")) return "location";
    return "spectacle";
}

QList<ParsedEvent> ScheduleParser::parse(const QString& text, int seasonStartYear)
{
    QList<ParsedEvent> result;
    QSet<QString> seen;

    QString normalizedText = text;
    normalizedText.replace("\r\n", "\n").replace('\r', '\n').replace(QChar(0x00A0), ' ');
    const QStringList lines = normalizedText.split('\n');

    static const QRegularExpression monthHeader(
        QString(R"(^\s*(%1)\.?\s*(20\d\d)?\s*$)").arg(kMonths));
    static const QRegularExpression dayLine(
        QString(R"(^\s*(?:(?:%1)\.?\s+)?(\d{1,2})(?:er)?(?![\d/.:h])\b)").arg(kWeekdays));

    int curMonth = 0, curYear = 0;

    struct Pending {
        QList<QDate> days;
        QString title;
        QString context;
        QString source;
    };
    QList<Pending> pending;

    auto flush = [&]() {
        for (const Pending& p : pending) {
            if (p.title.isEmpty()) continue;
            const QString type = guessType(p.title + " " + p.context);
            for (const QDate& d : p.days) {
                const QString key = d.toString(Qt::ISODate) + "|" + p.title.toLower();
                if (seen.contains(key)) continue;
                seen.insert(key);
                result.append({d, p.title, type, p.source});
            }
        }
        pending.clear();
    };

    for (const QString& rawLine : lines) {
        const QString line = rawLine.trimmed();
        if (line.isEmpty()) continue;
        const QString low = foldAccents(line);

        // En-tête de mois : « JANVIER 2027 »
        const auto mh = monthHeader.match(low);
        if (mh.hasMatch()) {
            flush();
            curMonth = monthFromName(mh.captured(1));
            curYear = fixYear(mh.captured(2).toInt(), curMonth, seasonStartYear);
            continue;
        }

        QList<Found> dates = findDates(low, seasonStartYear);

        // Ligne « 12 Titre » sous un en-tête de mois
        if (dates.isEmpty() && curMonth > 0) {
            const auto dl = dayLine.match(low);
            if (dl.hasMatch()) {
                const QDate d(curYear, curMonth, dl.captured(1).toInt());
                if (d.isValid()) dates.append({int(dl.capturedStart()), int(dl.capturedEnd()), d, d});
            }
        }

        if (dates.isEmpty()) {
            // Ligne sans date : titre de l'entrée précédente (cellules de tableau sur plusieurs lignes)
            if (!pending.isEmpty()) {
                Pending& last = pending.last();
                if (last.title.isEmpty() && !isOnlyTypeWord(line)) {
                    last.title = titleFromLine(line, {});
                    last.source += " / " + line;
                } else {
                    last.context += " " + line;
                }
            }
            continue;
        }

        flush();
        Pending p;
        for (const Found& f : dates)
            for (QDate d = f.from; d <= f.to; d = d.addDays(1)) p.days.append(d);
        p.title = titleFromLine(line, dates);
        p.context = line;
        p.source = line;
        pending.append(p);
    }
    flush();
    std::sort(result.begin(), result.end(), [](const ParsedEvent& a, const ParsedEvent& b) { return a.date < b.date; });
    return result;
}
