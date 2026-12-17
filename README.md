# Régie Technique – Spectacle Chauny (application PC en C++)

Version bureau (C++ / Qt 6) de l'intranet de la régie technique de la salle de spectacle de Chauny.
Elle reprend toutes les fonctions de la version web et se synchronise avec **le même Firebase**
(`chauny-f8726`) : ce qui est modifié dans l'application apparaît sur le site, et inversement
(rafraîchissement automatique toutes les 20 secondes).

## Fonctions

- **Connexion** Administrateur (`ADMINCHAUNY` / `ADMIN`, comme le site) ou Technicien / Invité (lecture seule).
- **Stock gélatines LEE** : les 266 références, recherche, filtres (En stock, PC 1 kW, PC 2 kW, Rouleau, Découpe),
  modification des quantités par format (admin).
- **Planning saison 2026 / 2027** (septembre 2026 → juillet 2027) : ajout d'événements sur un ou plusieurs jours,
  modification, suppression, 5 catégories (Spectacle, Scolaire, Résidence, Location, Maintenance).
- **PDF dans l'emploi du temps** (nouveau) :
  - dans la fiche d'un événement, bouton **« Ajouter un PDF… »** (fiche technique, plan de feux, contrat…) ;
  - **glisser-déposer** un PDF depuis l'Explorateur Windows sur un **jour** (crée un événement avec ce PDF,
    nommé d'après le fichier) ou directement sur un **événement** existant (le PDF y est joint) ;
  - les événements avec PDF sont marqués d'un 📎 dans le calendrier ;
  - un clic sur l'événement ouvre sa fiche, puis **« Ouvrir »** affiche le PDF dans la visionneuse intégrée
    (pages, zoom) ou dans le lecteur PDF du PC. Les techniciens peuvent consulter les PDF mais pas les modifier.
- Fonctionne **hors ligne** : tout est aussi enregistré sur le PC.

> Les PDF sont copiés et conservés **sur le PC** où ils ont été ajoutés
> (`%APPDATA%\SpectacleChauny\RegieChauny\pdfs`). Les événements, eux, sont partagés via Firebase.

## Télécharger l'application Windows (sans rien installer)

Chaque push sur GitHub compile automatiquement l'application :
1. Onglet **Actions** du dépôt → dernier run **« Build Windows »** réussi.
2. En bas de la page, télécharger l'artefact **ChaunyRegie-Windows** (zip).
3. Dézipper et lancer **`ChaunyRegie.exe`**.

## Compiler soi-même

Prérequis : Qt 6.5+ (modules *Qt PDF* conseillé), CMake 3.16+, un compilateur C++17
(Visual Studio 2022 sous Windows, ou g++ / clang).

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Sous Windows avec Qt Creator : *Fichier → Ouvrir un fichier ou projet…* → `CMakeLists.txt`, puis ▶.

Sans le module Qt PDF, l'application compile quand même : les PDF s'ouvrent alors avec le lecteur PDF du système.

## Organisation du code

| Fichier | Rôle |
|---|---|
| `src/main.cpp` | Démarrage, thème, écran de connexion |
| `src/DataStore.*` | Données (stock, planning, PDF), sauvegarde locale JSON, synchro Firestore (API REST) |
| `src/SeedData.h` | Catalogue LEE, stock initial et planning par défaut (repris de la version web) |
| `src/LoginDialog.*` | Connexion Administrateur / Technicien |
| `src/MainWindow.*` | Fenêtre principale et navigation |
| `src/DashboardPage.*` | Tableau de bord |
| `src/StockPage.*`, `src/StockDialog.*` | Catalogue et gestion du stock |
| `src/PlanningPage.*` | Calendrier de la saison, glisser-déposer de PDF |
| `src/EventDialog.*` | Fiche événement et PDF joints |
| `src/PdfViewer.*` | Visionneuse PDF |
| `web/index.html` | Version web d'origine |
