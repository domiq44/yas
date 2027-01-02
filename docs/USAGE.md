# Utilisation de `yas`

Guide de référence rapide pour l'utilisateur final.

## Fonctionnalités

* **Interface 3 panneaux** : liste fichiers (gauche), infos répertoire (haut-droite), contenu/prévisualisation (bas-droite)
* **Navigation** : clavier (flèches, Page Up/Down, Home/End) + souris (molette, clics)
* **Prévisualisation** : texte et mode hexadécimal (16 octets/ligne, adresse + hex + ASCII)
* **Plein écran** : ouverture fichiers en plein écran défilable (`Échap` pour revenir)
* **Tri** : dossiers d'abord, puis alphabétique (`strcoll` locale) ; par nom (`n`, défaut), extension (`e`), taille (`s`), date (`d`)
* **Horloge temps réel** : bandeau avec date/heure rafraîchie chaque seconde
* **Redimensionnement** : adaptation automatique au resize terminal
* **Restauration CWD** : retour au répertoire de lancement à la sortie

---

## Installation

```bash
# Linux / macOS
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/yas

# Windows (MSYS2 MINGW64)
pacman -S mingw-w64-x86_64-gcc mingw-w64-x86_64-cmake mingw-w64-x86_64-ncurses
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

Prérequis : compilateur C99, `ncursesw` (ou `ncurses`) + headers, `cmake`.
Options sanitizers/couverture et commandes qualité : voir [AGENTS.md](../AGENTS.md) §2.

---

## Lancement

```bash
./build/yas                 # Dernier répertoire (ou courant au premier lancement)
./build/yas /chemin/vers/dir  # Répertoire donné
```

Sans argument, `yas` restaure le dernier répertoire visé stocké dans
`~/.config/yas/yas.cfg` (ou le répertoire courant au premier lancement).

---

## Interface

L'écran est divisé en **4 zones** :

```text
┌────────────────────────┬────────────────────────────────────────┐
│ BANDEAU : "Files in <répertoire>" + horloge (rafraîchie/s)      │
├────────────────────────┼────────────────────────────────────────┤
│ GAUCHE                 │ HAUT-DROITE                            │
│ Liste fichiers         │ Infos : version, nb fichiers/dossiers, │
│ (dossiers en premier)  │ mémoire disponible                     │
│                        ├────────────────────────────────────────┤
│                        │ BAS-DROITE                             │
│                        │ Contenu fichier sélectionné            │
│                        │ (texte ou hexadécimal)                 │
└────────────────────────┴────────────────────────────────────────┘
```

---

## Commandes clavier

| Touche | Contexte | Action |
| -------- | ---------- | -------- |
| `↑` / `↓` | Liste / Plein écran | Déplacer sélection / Défiler contenu |
| `Page↑` / `Page↓` | Liste / Plein écran | Défilement par page |
| `Home` / `End` | Liste / Plein écran | Début / fin : sélection dans la liste, défilement en plein écran |
| `?` | Partout | Afficher / masquer l'aide |
| `n`/`e`/`s`/`d` | Liste | Trier nom/ext/taille/date |
| `Entrée` | Liste | Ouvrir : dossier → descendre, Fichier → plein écran |
| `Échap` | Plein écran / Liste | Quitter plein écran → Remonter → Quitter (au dossier initial) |
| `Alt+H` / `Alt+T` | Plein écran / liste | Basculer mode hexadécimal ↔ texte (bascule interne en liste) |
| `Ctrl-L` | Partout | Redessiner l'écran |

> **Note** : `q`/`Q` équivaut à `Échap` (quitter plein écran → remonter → quitter l'application au dossier initial). Les raccourcis sont reconfigurables dans
> `~/.config/yas/yas.cfg` (section `[keys]`), lu au lancement ; les
> séquences CSI (ex. `[18~`) restent disponibles en surcharge.

---

## Commandes souris

| Action | Zone | Effet |
| -------- | ------ | ------- |
| Molette haut/bas | Liste / Plein écran | Défilement |
| Clic gauche | Liste | Sélectionner la ligne |
| Double-clic gauche | Liste | Ouvrir l'entrée (équivaut à `Entrée`) |
| **Clic droit** | Partout | Comportement `Échap` (quitter plein écran / remonter / quitter) |

---

## Redimensionnement

Le terminal est redimensionné automatiquement : les trois vues
se recalculent instantanément.

---

## Fichiers spéciaux

* `..` : Remonter au répertoire parent (absent à la racine `/`)
* `.` : Masqué (courant)
* Dossiers : affichés avec `<dir>` à la place de la taille
* Fichiers binaires : mode hex recommandé (`Alt+H`)
* Liens symboliques : `lstat` est utilisé, donc les liens ne sont pas suivis ;
  un lien apparaît comme un fichier (non-dossier) avec sa propre taille, même
  si la cible est un répertoire ou n'existe plus.

---

## Configuration

`yas` lit `~/.config/yas/yas.cfg` au lancement. La section `[keys]`
permet de reconfigurer les raccourcis clavier :

```ini
[keys]
sort_name = n
sort_ext  = e
sort_size = s
sort_date = d
quit      = ESC
```

Les valeurs supportées sont `ESC`, une lettre simple (ex: `d`), ou une
séquence post-ESC (ex: `[A`). Les seules clés reconnues sont `sort_name`,
`sort_ext`, `sort_size`, `sort_date`, `toggle_hex`, `toggle_text` et
`quit`/`escape` : les autres touches (navigation, aide, mouse) ne sont pas
reassignables. Les F-keys ne sont pas prises en charge : une affectation
F-key est ignorée avec un avertissement sur stderr.
Le fichier est lu par le module `keyconf` (sans ncurses) et surcharge les
mappings par défaut en mémoire ; il n'est pas réécrit par l'application
(`keyconf_create_default` existe mais n'est pas appelée au démarrage). À la
sortie, `yas` met à jour `last_dir` et la taille de fenêtre dans
`~/.config/yas/yas.cfg` (best-effort).

---

## Vérification des artefacts

Les releases publient `SHA256SUMS` et des fichiers `.sha256` pour chaque
archive :

```bash
sha256sum -c SHA256SUMS
# ou, pour une archive précise :
sha256sum -c yas-vX.Y.Z-linux.tar.gz.sha256
```

La version embarquée se vérifie avec `./yas --version`.

---

## Raccourcis mémo

| Vouloir... | Faire |
| ------------ | ------- |
| Voir le contenu d'un fichier | `Entrée` (plein écran), `Échap` pour revenir |
| Éditer/visualiser en hex | `Entrée` → `Alt+H` / `Alt+T` pour basculer |
| Remonter d'un niveau | `Échap` (ou clic droit) |
| Quitter `yas` | `Échap` répété jusqu'au dossier de départ |
| Scroller vite | `Page↑`/`Page↓` ou molette souris |
