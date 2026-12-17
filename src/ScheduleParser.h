#pragma once
#include <QString>
#include <QStringList>
#include <QList>
#include <QDate>

// Lit le texte d'un emploi du temps (extrait d'un PDF) et en déduit les événements.
// Formats reconnus (en français) :
//   12/01/2027, 12/01/27, 12/01, 12.01.2027, 2027-01-12
//   mardi 12 janvier 2027, 12 janv., Mar 12 janvier
//   plages : du 2 au 4 juin, 2-4 juin, 02/06 - 04/06, 2 et 3 juin
//   en-têtes de mois (« JANVIER 2027 ») suivis de lignes « 12 Titre » ou « Mar 12 Titre »
//   tableaux : date dans une colonne, titre (et catégorie) dans les suivantes
// Année absente : saison 2026/2027 (septembre-décembre = 2026, janvier-août = 2027).
struct ParsedEvent {
    QDate date;
    QString title;
    QString type;      // spectacle, scolaire, residence, location, maintenance
    QString source;    // ligne d'origine (pour vérification)
};

namespace ScheduleParser {
QList<ParsedEvent> parse(const QString& text, int seasonStartYear = 2026);
QString guessType(const QString& text);
QString foldAccents(const QString& s); // minuscules sans accents, même longueur
QString compareKey(const QString& s);  // pour repérer les doublons (« Cœur De Scène » = « Coeur de scene »)
}
