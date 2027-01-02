# Architecture de `yas`

`yas` suit une architecture modulaire **SRP** (Single Responsibility Principle) :
**1 fichier `.c`/`.h` = 1 module, 1 responsabilité unique**.
Les modules sont organisés en **trois couches strictement séparées**.

---

## Arborescence du projet

```text
yas/
├── AGENTS.md              # Guide de codage et conventions
├── CMakeLists.txt         # Build CMake (Linux et Windows/MinGW)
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
│   ├── help_view.h
│   ├── info_view.h
│   ├── keymap.h
│   ├── keyconf.h          # Mapping de touches configurable
│   ├── layout.h
│   ├── main.h
│   ├── status.h
│   ├── utf8_console.h
│   ├── util.h
│   ├── version.h.in
│   └── view.h
├── src/                   # Implémentations (1 module = 1 .c)
│   ├── app.c
│   ├── banner.c
│   ├── content_view.c
│   ├── cwd.c
│   ├── entry.c
│   ├── files_view.c
│   ├── help_view.c
│   ├── info_view.c
│   ├── keymap.c
│   ├── keyconf.c          # Lecture ~/.config/yas/yas.cfg
│   ├── layout.c
│   ├── main.c
│   ├── platform.c
│   ├── status.c
│   ├── util.c
│   └── view.c
└── tests/
    ├── support/
    │   └── test.h         # Framework de test maison (sans dépendance externe)
    └── test_*.c           # 17 suites, une par module testable
```

---

## Trois couches

| Couche | Modules | ncurses | Testable | Responsabilité |
| -------- | --------- | --------- | ---------- | ---------------- |
| Modèle | `util`, `entry`, `layout`, `keymap`, `keyconf`, `cwd`, `platform` | Non | Oui | Logique pure : formatage, répertoire, géométrie, clavier, mapping touches, CWD, appels système, conversion console |
| Vues | `view`, `banner`, `files_view`, `info_view`, `content_view`, `help_view`, `status` | Oui | Oui (stub) | Dessin ncurses, fenêtres, rendu |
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
       ├─ content_view
       ├─ status
       ├─ help
       └─ platform (taille terminal, mémoire, mkdir/stat, UTF-8)
            ↓ (modèle, sans ncurses)
       ├─ entry
       ├─ layout
       ├─ keymap
       ├─ keyconf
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
      ├─ cible = argv[1] > last_dir(cfg) > "."
      ├─ chdir(cible) + keyconf_defaults + keyconf_load # Mapping touches (yas.cfg)
      ├─ getcwd + dirlist_load()         # Charge répertoire (modèle entry)
      ├─ initscr() + keypad + mousemask  # Init ncurses
      ├─ create views (banner, status, help, files, info, content)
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
        │                    ├─ caractères    → keymap_from_char (q/j/g/h/t/m/?/n/e/s/d...)
        │                    └─ ESC + seq    → keyconf CSI ? → configured action,
        │                                      else keymap_decode() →
        │                                      KEYACT_ESC/HEX/TEXT/PPAGE/NPAGE
        │
        ├─ KEYACT_TICK     → banner_render (horloge) + sync taille terminal
        ├─ KEYACT_ESC      → aide visible ? masquer : fullscreen? exit FS : app_go_up()? break
        ├─ KEYACT_RESIZE   → app_layout + clear/refresh
        ├─ KEYACT_SORT_*   → dirlist_sort() + re-clamp files_view
        └─ Autres          → app_handle_key() → app_render()
      │
      ▼
4. NETTOYAGE
      ├─ endwin()
      ├─ destroy views (content, info, files, banner, status, help)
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
| ------ | ---- | -------------- | -------------- |
| `util` | Formatage & calculs | — | `util_human_size`, `util_format_time`, `util_format_entry_line`, `util_scrollbar*`, `util_click_action`, `util_format_hex_line` |
| `entry` | Modèle répertoire | `Entry`, `DirList`, `SortMode` | `dirlist_load/free/count/dir_count/get`, `dirlist_sort`, `dirlist_sort_mode` |
| `layout` | Géométrie terminal | `Layout` | `layout_compute(rows, cols)` |
| `keymap` | Décodage clavier | `KeyAction` (enum) | `keymap_decode(seq, len)`, `keymap_from_char(ch)` |
| `keyconf` | Mapping touches configurable | `KeyMap` | `keyconf_defaults`, `keyconf_load`, `keyconf_lookup_*` |
| `cwd` | Répertoire courant | — | `cwd_save(buf, n)`, `cwd_restore(buf)`, `cwd_load/save_last_dir`, `cwd_load/save_win_size`, `cwd_ensure_config_dir` |
| `platform` | Abstraction OS (taille terminal, mémoire, mkdir/stat, UTF-8→console) | — | `yas_get_terminal_size`, `yas_mem_available`, `yas_mkdir`, `yas_stat`, `yas_utf8_to_console` |

---

## Modules des vues (détails dans [VIEWS.md](VIEWS.md))

| Module | Rôle | Type | Cycle de vie |
| ------ | ---- | ---- | ------------ |
| `view` | Fenêtre bordée + titre | `View` | `create/destroy`, `draw_frame`, `inner_*`, `window` |
| `banner` | Barre 1 ligne (reverse video) | `Banner` | `create/destroy/resize`, `render(left, right)` |
| `files_view` | Liste scrollable + sélection | `FilesView` | `create/destroy/resize`, `set_dir`, `move`, `set_selection`, `render`, `selected`, `index_at` |
| `info_view` | Résumé répertoire + mémoire | `InfoView` | `create/destroy/resize`, `render(DirList*)` |
| `content_view` | Contenu fichier (texte/hex) | `ContentView` | `create/destroy/resize`, `scroll`, `set_hex/toggle_hex`, `render(Entry*)` |
| `help_view` | Fenêtre d'aide (overlay) | `HelpView` | `create/destroy/resize`, `show/hide/toggle`, `is_visible`, `render(rows, cols)` |
| `status` | Barre d'état inférieure | `Status` | `create/destroy/resize`, `render(left, right)` |

---

## Module application (détails dans [APP.md](APP.md))

| Module | Rôle | API |
| ------ | --- | --- |
| `app` | État global + boucle événements | `app_run(dir)`, `app_layout()`, `app_render()`, `read_action()`, `app_handle_key()`, `app_enter_selected()`, `app_go_up()`, `app_handle_mouse()` |
| `main` | Point d'entrée | `main(argc, argv)` → `app_run(argv[1] or ".")` |

---

## Principes directeurs

1. **SRP strict** : un module = une raison de changer
2. **Séparation modèle/vue** : le modèle ne sait pas qu'il est affiché
3. **Testabilité** : tous les modules du modèle sont couverts par des tests unitaires (196 tests : 130 modèle, 54 vues/helpers, 12 app)
4. **Robustesse** : dimensions ≥ 1, `newwin` jamais NULL, gestion erreurs `chdir`/`opendir`/`malloc`
5. **Zéro dépendance circulaire** : graphe de dépendances acyclique descendant
