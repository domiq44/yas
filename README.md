# yas

**yas** est un navigateur de fichiers en mode texte écrit en **C99** avec
**ncurses** : interface à trois panneaux, prévisualisation texte/hexadécimal,
navigation clavier et souris.

> **Note historique** : implémentation d'une partie du shareware **YAS**
> (Pieter Hintjens, 1994, Windows 3.x), repris ici en mode texte ncurses
> sous Linux/Unix.

## Démarrage rapide

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/yas            # répertoire courant
./build/yas /chemin    # répertoire donné
```

Prérequis : compilateur C99, `ncursesw` (ou `ncurses`) + headers, `cmake`.
Options de build (sanitizers, couverture) et commandes qualité dans
[AGENTS.md](AGENTS.md) §2 ; structure du projet dans
[docs/ARCHITECTURE.md](docs/ARCHITECTURE.md).

## Documentation

| Document | Contenu |
| --- | --- |
| [docs/USAGE.md](docs/USAGE.md) | Guide utilisateur : installation, interface, commandes, configuration |
| [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) | Architecture modulaire, couches, dépendances, flux, build |
| [docs/MODEL.md](docs/MODEL.md) | Couche modèle : `util`, `entry`, `layout`, `keymap`, `keyconf`, `cwd`, `platform`, `main` (plus helpers UTF-8) |
| [docs/VIEWS.md](docs/VIEWS.md) | Couche vues IHM : `view`, `banner`, `status`, `files_view`, `info_view`, `content_view`, `help_view` |
| [docs/APP.md](docs/APP.md) | Couche application : `app` (état, boucle), `main` |
| [AGENTS.md](AGENTS.md) | Guide de codage, conventions, tests, qualité |

## Licence

Licence MIT : voir [LICENSE](LICENSE).
