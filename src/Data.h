#pragma once
#include <QString>
#include <QStringList>
#include <QList>
#include <vector>

// Une gélatine du catalogue LEE Filters
struct Gel {
    QString ref;
    QString nom;
    QString hex;
};

// Quantités par format pour une gélatine
struct StockItem {
    bool inStock = false;
    int pc1 = 0;
    int pc2 = 0;
    int rouleau = 0;
    int decoupe = 0;
    int total() const { return pc1 + pc2 + rouleau + decoupe; }
};

// Un événement du planning (un événement = un jour, comme dans la version web)
struct PlanningEvent {
    QString id;
    QString date;  // AAAA-MM-JJ
    QString title;
    QString type;  // spectacle, scolaire, residence, location, maintenance
};
