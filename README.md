# yas

**yas** (Yet Another Shell) est un navigateur de fichiers en mode texte
écrit en **C99** utilisant **ncurses**. Il propose une interface à trois
panneaux avec prévisualisation de fichiers, mode hexadécimal, et navigation
clavier/souris complète.

> **Note historique** : ce projet est une **implémentation d'une toute petite partie**
> du shareware **YAS (Yet Another Shell)** écrit par **Pieter Hintjens** en **1994**
> pour **Windows 3.x**. L'original proposait une interface à panneaux multiples,
> prévisualisation, et navigation clavier/souris — concepts repris ici en mode
> texte ncurses sous Linux/Unix.

---

## Fonctionnalités

* **Interface 3 panneaux** : liste fichiers (gauche), infos répertoire
  (haut-droite), contenu/prévisualisation (bas-droite)
* **Navigation** : clavier (flèches, Page Up/Down, Home/End) + souris
  (molette, clics)
* **Prévisualisation** : texte et mode hexadécimal (16 octets/ligne,
  adresse + hex + ASCII)
* **Plein écran** : ouverture fichiers en plein écran défilable (ESC
  pour revenir)
* **Tri intelligent** : dossiers d'abord, puis alphabétique (`strcoll`
  locale-aware). Tri par nom (F7, défaut), extension (F8), taille (F9) et
  date ('d').
* **Horloge temps réel** : bandeau avec date/heure rafraîchie chaque
  seconde
* **Redimensionnement** : adaptation automatique au resize terminal
* **Restauration CWD** : retour au répertoire de lancement à la sortie

---

## Installation

### Prérequis

* Compilateur C99 (gcc, clang)
* `ncursesw` (wide-char) ou `ncurses` + headers de développement
* `make`
* Optionnel : `clang-format`, `clang-tidy`, `cppcheck`, `gcovr`
  (qualité/code coverage)

### Compilation

```bash
# Build release (optimisé)
make

# Build avec sanitizers (ASan + UBSan) pour débug
make sanitize

# Nettoyage
make clean
```

L'exécutable `yas` est créé à la racine du projet.

---

## Configuration

`yas` lit `~/.config/yas/yas.cfg` au lancement. La section `[keys]`
permet de reconfigurer les raccourcis clavier :

```ini
[keys]
sort_name = F7
sort_ext  = F8
sort_size = F9
sort_date = d
quit      = ESC
```

Les valeurs supportées sont `F1`..`F15`, `ESC`, une lettre simple (ex: `d`),
ou une séquence post-ESC (ex: `[A`, `[18~`). Le fichier est lu par le module
`keyconf` (sans ncurses) et surcharge les mappings par défaut en mémoire ;
il n'est pas réécrit par l'application.

---

## Utilisation

```bash
# Répertoire courant
./yas

# Répertoire spécifique
./yas /etc
./yas ~/Documents
```

### Interface

```text
┌─────────────────────────────────────────────────────────────────────┐
│ Files in /home/user                                    2026-11-30 10:30:45 │
├──────────────────────────┬──────────────────────────────────────────┤
│                          │                                          │
│   Liste des fichiers     │   Info répertoire                        │
│   (dossiers en premier)  │   ┌──────────────────────────────────┐   │
│                          │   │ yas version 1.0                  │   │
│   ▸ Documents/           │   │ Files in dir : 42                │   │
│   ▸ Downloads/           │   │ Directories  : 12                │   │
│     README.md       1.2K │   │ Mem available: 8.45 GB           │   │
│     Makefile         2.5K │   └──────────────────────────────────┘   │
│                          │                                          │
│                          │   Contenu / Prévisualisation             │
│                          │   ┌──────────────────────────────────┐   │
│                          │   │ View Window                      │   │
│                          │   │ int main(int argc, char **argv)  │   │
│                          │   │ {                                │   │
│                          │   │     return app_run(dir);         │   │
│                          │   │ }                                │   │
│                          │   └──────────────────────────────────┘   │
└──────────────────────────┴──────────────────────────────────────────┘
```

### Commandes clavier

| Touche | Action |
| -------- | -------- |
| `↑` / `↓` | Navigation liste (ou défilement contenu en plein écran) |
| `Page↑` / `Page↓` | Défilement par page |
| `Home` / `End` | Première / dernière entrée |
| `F7` / `F8` / `F9` / `F10` | Trier par nom / extension / taille / date |
| `Entrée` | Ouvrir : dossier (descendre) ou fichier (plein écran) |
| `Échap` | Quitter plein écran → remonter → quitter au dossier initial |
| `Alt+H` / `Alt+T` | Basculer mode hexadécimal ↔ texte (plein écran) |
| `q` / `Q` | *Ne quitte plus* (utiliser `Échap`) |

### Commandes souris

| Action | Effet |
| -------- | ------- |
| Molette haut/bas | Défilement liste (ou contenu en plein écran) |
| Clic gauche | Sélectionner une ligne |
| Double-clic gauche | Ouvrir l'entrée sélectionnée |
| **Clic droit** | Comportement `Échap` (quitter plein écran / remonter / quitter) |

---

## Architecture

`yas` suit le principe **SRP** (Single Responsibility Principle) :
**1 fichier `.c`/`.h` = 1 module, 1 responsabilité**.

### Structure du projet

```text
yas/
├── AGENTS.md              # Guide de codage et conventions
├── Makefile               # Build, test, coverage, lint, format
├── README.md              # Ce fichier
├── build/                 # Artefacts (git-ignored)
├── docs/                  # Documentation technique
│   ├── ARCHITECTURE.md    # Architecture modulaire & flux
│   ├── APP.md             # Couche application (orchestration)
│   ├── MODEL.md           # Couche modèle (logique pure, testable)
│   ├── USAGE.md           # Guide utilisateur (ce README en résumé)
│   └── VIEWS.md           # Couche vues IHM (ncurses)
├── include/               # En-têtes publics (1 module = 1 .h)
├── src/                   # Implémentations (1 module = 1 .c)
└── tests/
    ├── support/
    │   └── test.h         # Framework de test maison (sans dépendance)
    └── test_*.c           # Une suite par module testable
```

### Trois couches strictement séparées

| Couche | Modules | ncurses | Testable |
| -------- | --------- | --------- | ---------- |
| **Modèle** | `util`, `entry`, `layout`, `keymap`, `cwd` | Non | Oui |
| **Vues** | `view`, `banner`, `files_view`, `info_view`, `content_view` | Oui | Non |
| **Application** | `app`, `main` | Oui | Non |

**Règle** : les couches ne dépendent que de la couche inférieure.

```text
main → app → { banner, files_view, info_view, content_view } → view
                    ↓
              { entry, layout, keymap, cwd, util }
```

Le modèle (logique pure) ne dépend d'aucune couche supérieure ni de
ncurses → **testable unitairement sans terminal**.

---

## Tests et Qualité

```bash
# Tests unitaires (64 tests, modules sans ncurses)
make test

# Couverture de code (gcov + gcovr HTML)
make coverage

# Formatage code (clang-format)
make format

# Analyse statique (clang-tidy : bugprone, clang-analyzer, modernize...)
make lint

# Analyse statique (cppcheck)
make cppcheck

# Aide complète
make help
```

### Couverture actuelle (modules modèle)

* **Lignes** : ~91%
* **Fonctions** : 100%
* **Branches** : ~79%
* **Décisions** : ~79%

---

## Développement

### Conventions de code (AGENTS.md)

* **C99 standard**, pas de C++
* **Cartouche** en tête de chaque fichier `.c`/`.h`
* **Commentaire 1 ligne** avant chaque fonction (intention)
* **SRP** : 1 module = 1 responsabilité
* **Gestion mémoire** : `*_free`, `free`, `delwin` systématiques
* **Robustesse** : cas limites (terminal 0×0, `newwin` NULL)

### Workflow recommandé

```bash
# 1. Format avant commit
make format

# 2. Vérifications
make lint
make cppcheck

# 3. Tests
make test

# 4. Couverture (optionnel)
make coverage
```

### Ajouter un module

1. Créer `include/module.h` + `src/module.c` avec cartouche
2. Ajouter tests dans `tests/test_module.c` (si sans ncurses)
3. Mettre à jour `Makefile` (`SRCS`, `LIB_SRCS` si modèle)
4. Documenter dans `docs/MODEL.md` ou `docs/VIEWS.md`
5. Mettre à jour `README.md` si nécessaire

---

## Documentation détaillée

| Document | Contenu |
| ---------- | --------- |
| [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) | Architecture modulaire, couches, dépendances, flux d'exécution |
| [docs/MODEL.md](docs/MODEL.md) | Couche modèle : `util`, `entry`, `layout`, `keymap`, `cwd` (API, types, tests) |
| [docs/VIEWS.md](docs/VIEWS.md) | Couche vues : `view`, `banner`, `files_view`, `info_view`, `content_view` |
| [docs/APP.md](docs/APP.md) | Couche application : `app` (état, boucle, événements), `main` |
| [docs/USAGE.md](docs/USAGE.md) | Guide utilisateur condensé (commandes, interface) |
| [AGENTS.md](AGENTS.md) | Guide de codage, conventions, principes SRP, tests AAA |

---

## Licence

Projet personnel / éducatif. Code libre d'utilisation.

---

## Contribution

Les suggestions et corrections sont bienvenues. Respecter :

1. `make format` avant toute PR
2. `make test` doit passer
3. Conventions `AGENTS.md` (cartouches, commentaires, SRP)
4. Documentation mise à jour si API changée
