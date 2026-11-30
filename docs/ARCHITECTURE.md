# Architecture de `yas`

`yas` suit une architecture modulaire **SRP** (Single Responsibility Principle) :
**1 fichier `.c`/`.h` = 1 module, 1 responsabilité unique**.
Les modules sont organisés en **trois couches strictement séparées**.

---

## Arborescence du projet

```text
yas/
├── AGENTS.md              # Guide de codage et conventions
├── Makefile               # Build, test, coverage, lint, format, sanitize
├── README.md              # Documentation principale (point d'entrée)
├── build/                 # Artefacts (objets, binaires, coverage) — git-ignored
├── docs/                  # Documentation technique par couche
│   ├── ARCHITECTURE.md    # Ce fichier
│   ├── APP.md             # Couche application (orchestration + boucle)
│   ├── MODEL.md           # Couche modèle (logique pure, testable)
│   ├── USAGE.md           # Guide utilisateur
│   └── VIEWS.md           # Couche vues IHM (ncurses)
├── include/               # En-têtes publics (1 module = 1 .h)
│   ├── app.h
│   ├── banner.h
│   ├── content_view.h
│   ├── cwd.h
│   ├── entry.h
│   ├── files_view.h
│   ├── info_view.h
│   ├── keymap.h
│   ├── keyconf.h          # Mapping de touches configurable
│   ├── layout.h
│   ├── util.h
│   └── view.h
├── src/                   # Implémentations (1 module = 1 .c)
│   ├── app.c
│   ├── banner.c
│   ├── content_view.c
│   ├── cwd.c
│   ├── entry.c
│   ├── files_view.c
│   ├── info_view.c
│   ├── keymap.c
│   ├── keyconf.c          # Lecture ~/.config/yas/yas.cfg
│   ├── layout.c
│   ├── main.c
│   ├── util.c
│   └── view.c
└── tests/
    ├── support/
    │   └── test.h         # Framework de test maison (sans dépendance externe)
    └── test_*.c           # Une suite par module testable (5 modules)
```

---

## Trois couches

| Couche | Modules | ncurses | Testable | Responsabilité |
| -------- | --------- | --------- | ---------- | ---------------- |
| Modèle | `util`, `entry`, `layout`, `keymap`, `keyconf`, `cwd` | Non | Oui | Logique pure : formatage, répertoire, géométrie, clavier, mapping touches, CWD |
| Vues | `view`, `banner`, `files_view`, `info_view`, `content_view` | Oui | Non | Dessin ncurses, fenêtres, rendu |
| Application | `app`, `main` | Oui | Non | Orchestration, état global, boucle d'événements |

---

## Règle de dépendances

**Les couches ne dépendent que de la couche inférieure** (flux descendant) :

```text
main
  └─ app
       ├─ banner
       ├─ files_view
       ├─ info_view
       └─ content_view
            └─ view
       ↓ (modèle, sans ncurses)
       ├─ entry
       ├─ layout
       ├─ keymap
       ├─ cwd
       └─ util
```

* Le **modèle** ne connaît ni ncurses, ni les vues, ni l'application
  → **testable sans terminal**
* Les **vues** ne connaissent que `view` (base) et le modèle (données read-only)
* L'**application** est la seule à connaître l'ensemble des modules

---

## Flux d'exécution

```text
1. main(argc, argv)
      │
      ▼
2. app_run(dir)
      ├─ cwd_save(initial_dir)           # Sauvegarde répertoire de lancement
      ├─ keyconf_defaults + keyconf_load # Mapping touches (yas.cfg)
      ├─ chdir(dir) + dirlist_load()     # Charge répertoire (modèle entry)
      ├─ initscr() + keypad + mousemask  # Init ncurses
      ├─ create views (banner, files, info, content, view)
      ├─ app_layout()                    # Géométrie via layout_compute()
      └─ refresh() + app_render()        # Premier dessin
      │
      ▼
3. BOUCLE PRINCIPALE (read_action → handle → render)
      │
      ├─ read_action()  ──► getch() + timeout(1000)
      │                    ├─ ERR          → KEYACT_TICK (horloge)
      │                    ├─ KEY_MOUSE    → KEYACT_MOUSE
      │                    ├─ KEY_RESIZE   → KEYACT_RESIZE
      │                    ├─ Touches sp.  → KEYACT_UP/DOWN/LEFT/RIGHT/
      │                    │                 PPAGE/NPAGE/HOME/END
       │                    ├─ '\n'/'\r'    → KEYACT_ENTER
       │                    └─ ESC + seq    → keymap_decode() →
       │                    │                 KEYACT_ESC/HEX/TEXT/SORT_*/...
       │                    │                 (F7=SORT_NAME, F8=SORT_EXT,
       │                    │                  F9=SORT_SIZE, F10=SORT_DATE)
       │
       ├─ KEYACT_TICK     → app_render_banner() seulement (horloge)
       ├─ KEYACT_ESC      → fullscreen? exit FS : app_go_up()? break (quit)
       ├─ KEYACT_RESIZE   → endwin/refresh/app_layout/clear/refresh
       ├─ KEYACT_SORT_*   → dirlist_sort() + re-clamp files_view
       └─ Autres          → app_handle_key() → app_render()
      │
      ▼
4. NETTOYAGE
      ├─ endwin()
      ├─ destroy views (content, info, files, banner)
      ├─ dirlist_free()
      └─ cwd_restore(initial_dir)        # Retour répertoire de lancement
```

---

## Découpage par responsabilité

| Couche | Responsabilité unique |
| -------- | ---------------------- |
| Modèle | Logique pure sans IHM : tailles lisibles, tri entrées, géométrie, décodage clavier, CWD |
| Vues | Dessin ncurses uniquement : 1 vue = 1 responsabilité (bandeau, liste, infos, contenu) |
| Application | Orchestration seule : état global, boucle événements, coordination |

---

## Modules du modèle (détails dans [MODEL.md](MODEL.md))

| Module | Rôle | Types exportés | API principale |
| -------- | ------ | ---------------- | ---------------- |
| `util` | Formatage & calculs | — | `util_human_size`, `util_format_time`, `util_format_entry_line`, `util_scrollbar*`, `util_click_action`, `util_format_hex_line` |
| `entry` | Modèle répertoire | `Entry`, `DirList`, `SortMode` | `dirlist_load/free/count/dir_count/get`, `dirlist_sort`, `dirlist_sort_mode` |
| `layout` | Géométrie terminal | `Layout` | `layout_compute(rows, cols)` |
| `keymap` | Décodage clavier | `KeyAction` (enum) | `keymap_decode(seq, len)`, `keymap_from_char(ch)` |
| `keyconf` | Mapping touches configurable | `KeyMap` | `keyconf_defaults`, `keyconf_load`, `keyconf_lookup_*` |
| `cwd` | Répertoire courant | — | `cwd_save(buf, n)`, `cwd_restore(buf)` |

---

## Modules des vues (détails dans [VIEWS.md](VIEWS.md))

| Module | Rôle | Type | Cycle de vie |
| -------- | ------ | ------ | -------------- |
| `view` | Fenêtre bordée + titre | `View` | `create/destroy`, `draw_frame`, `inner_*`, `window` |
| `banner` | Barre 1 ligne (reverse video) | `Banner` | `create/destroy/resize`, `render(left, right)` |
| `files_view` | Liste scrollable + sélection | `FilesView` | `create/destroy/resize`, `set_dir`, `move`, `set_selection`, `render`, `selected`, `index_at` |
| `info_view` | Résumé répertoire + mémoire | `InfoView` | `create/destroy/resize`, `render(DirList*)` |
| `content_view` | Contenu fichier (texte/hex) | `ContentView` | `create/destroy/resize`, `scroll`, `set_hex/toggle_hex`, `render(Entry*)` |

---

## Module application (détails dans [APP.md](APP.md))

| Module | Rôle | API |
|--------|------|-----|
| `app` | État global + boucle événements | `app_run(dir)`, `app_layout()`, `app_render()`, `read_action()`, `app_handle_key()`, `app_enter_selected()`, `app_go_up()`, `app_handle_mouse()` |
| `main` | Point d'entrée | `main(argc, argv)` → `app_run(argv[1] or ".")` |

---

## Principes directeurs

1. **SRP strict** : un module = une raison de changer
2. **Séparation modèle/vue** : le modèle ne sait pas qu'il est affiché
3. **Testabilité** : 100% du modèle couvert par tests unitaires (64 tests)
4. **Robustesse** : dimensions ≥ 1, `newwin` jamais NULL, gestion erreurs `chdir`/`opendir`/`malloc`
5. **Zéro dépendance circulaire** : graphe de dépendances acyclique descendant
