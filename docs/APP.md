# Couche Application — Orchestration & Boucle d'événements

Seule couche à connaître **tous les modules**. Initialise ncurses, gère
l'état global, pilote la boucle principale. Dépend de ncurses →
**non testable unitairement**.

---

## `app` — État global + Boucle principale

### Type `App` (état complet)

```c
typedef struct {
    DirList      dl;               // Répertoire chargé (modèle entry)
    char         curdir[1024];     // Répertoire courant
    char         initial_dir[1024]; // Répertoire de lancement (pour restauration)
    char         error[256];       // Dernier message d'erreur affiché
    int          has_error;        // 1 si error est affiché
    int          fullscreen;       // 1 = contenu plein écran, 0 = vue 3 panneaux
    int          quit_requested;   // Flag sortie (clic droit au dossier initial)
    int          mouse_enabled;    // 1 = souris active
    int          last_rows;        // Dernière hauteur connue (persistance)
    int          last_cols;        // Dernière largeur connue (persistance)
    MEVENT       mouse;            // Dernier événement souris
    KeyMap       keymap;           // Mapping de touches configuré (yas.cfg)
    Banner       banner;           // Bandeau supérieur
    Status       status;           // Barre d'état inférieure
    FilesView    files;            // Panneau gauche (liste)
    InfoView     info;             // Panneau haut-droite (infos)
    ContentView  content;          // Panneau bas-droite (contenu)
    HelpView     help;             // Fenêtre d'aide (overlay)
} App;
```

### API publique app

```c
// Point d'entrée unique : lance l'application sur `dir`
// (NULL/"." = cwd). Retourne EXIT_SUCCESS ou EXIT_FAILURE.
int app_run(const char *dir);
```

### Fonctions internes (statiques) app

#### Géométrie & rendu app

```c
// Recalcule layout complet (banner + 3 vues ou plein écran)
// Appelé au démarrage, sur KEYACT_RESIZE, entrée/sortie plein écran
static void app_layout(App *app);

// Dessine le bandeau : gauche=" Files in <curdir>", droite=horloge
static void app_render_banner(App *app);

// Rendu complet : banner + (fullscreen ? content : files+info+content)
static void app_render(App *app);
```

#### Boucle d'événements app

```c
// Lit une touche → KeyAction
// timeout(1000) → KEYACT_TICK (rafraîchit horloge)
// Gère : touches spéciales, souris, resize, ESC+seq (keymap), caractères simples
static KeyAction read_action(App *app);
```

#### Gestion actions app

```c
// Applique une KeyAction à l'état App
static void app_handle_key(App *app, KeyAction action);

// Gère événements souris (molette, clic gauche, clic droit)
static void app_handle_mouse(App *app);
```

#### Navigation répertoire app

```c
// Recharge la liste depuis app->curdir, en conservant l'ancienne
// liste si le chargement échoue. Renvoie 0 si succès, -1 sinon.
static int app_reload(App *app);

// Entrée sur sélection : dossier → chdir + reload, fichier → fullscreen=1
// En cas d'échec de reload, retour au répertoire précédent.
static void app_enter_selected(App *app);

// Remonte d'un niveau (chdir("..") + reload)
// Retourne 0 si déjà au initial_dir ou racine "/", 1 sinon
// En cas d'échec de reload, revient au répertoire précédent.
static int app_go_up(App *app);
```

#### Erreurs de navigation

* `app_enter_selected()` et `app_go_up()` mémorisent le répertoire courant ;
  si `chdir`, `getcwd` ou `app_reload()` échoue, ils restaurent le
  répertoire précédent et mettent `app->curdir` à jour.
* `app_reload()` affiche un message via `status_format_error()`
  (`"Erreur: impossible d'ouvrir '<path>': <strerror>"`) et le rend dans
  la status bar ; l'erreur est effacée à la prochaine touche ou après un
  rechargement réussi.
* `dirlist_load()` renseigne `errno` : `EINVAL` pour des arguments invalides,
  `ENOMEM` pour une allocation qui échoue, ou l'erreur de `opendir()` pour
  un chemin inaccessible.
* Un échec du chargement initial (démarrage) reste fatal : message sur
  stderr et code de sortie `EXIT_FAILURE`.

---

## `main` — Point d'entrée programme

```c
int main(int argc, char **argv)
{
    const char *dir = ".";
    YasArgResult r = yas_parse_args(argc, argv, &dir);
    if (r == YAS_ARG_HELP) {
        yas_print_help();
        return EXIT_SUCCESS;
    }
    if (r == YAS_ARG_VERSION) {
        yas_print_version();
        return EXIT_SUCCESS;
    }
    return app_run(dir);
}
```

(`yas_print_help`/`yas_print_version` sont statiques dans `main.c`)

* `--help` / `--version` : sortie sur stdout, code de sortie 0.
* Option inconnue ou plus d'un argument positionnel : message d'erreur sur
  stderr, puis `app_run(".")` (l'application démarre quand même).
* Un seul argument positionnel : répertoire de départ (défaut `"."`).

---

## Boucle principale — Détail

```text
app_run(dir)
│
├─ 1. INITIALISATION
│   ├─ setlocale(LC_ALL, "")           // UTF-8 pour glyphes (scrollbar, hex)
│   ├─ cwd_save(startdir)              // Sauvegarde répertoire lancement
│   ├─ cible = argv[1] > last_dir(cfg) > "."
│   │        // last_dir obsolète : si le chdir échoue, on repart sur "."
│   ├─ chdir(cible) + getcwd(curdir)   // Échec -> stderr + EXIT_FAILURE
│   ├─ keyconf_defaults + keyconf_load # Mapping touches (yas.cfg)
│   ├─ dirlist_load(&dl, curdir)       // 0 = OK, -1 = erreur (arrêt si initial)
│   ├─ initial_dir = curdir
│   ├─ initscr() + cbreak() + noecho()
│   ├─ keypad(stdscr, TRUE)            // Traduction touches spéciales +
│   │                                   // prérequis souris
│   ├─ set_escdelay(50)                // ESC seul rapide (50ms) vs séquences
│   ├─ mousemask(ALL_MOUSE_EVENTS)     // Active événements souris
│   ├─ curs_set(0)                     // Cache curseur
│   ├─ start_color() + use_default_colors()
│   ├─ create views (files, info, content, banner, status, help)
│   │   géométrie 1×1 temporaire
│   ├─ files_view_set_dir(&files, &dl) // Bind données
│   ├─ app_layout(&app)                // Calcule vraies géométries
│   ├─ refresh() + app_render(&app)    // Premier dessin
│   └─ timeout(1000)                   // 1s pour KEYACT_TICK (horloge)
│
├─ 2. BOUCLE INFINIE
│   while (1) {
│       action = read_action(&app);
│
│       if (action == KEYACT_TICK) {
│           app_render_banner(&app);   // Horloge seule
│           continue;
│       }
│
│       if (action == KEYACT_ESC) {
│           if (app.fullscreen) {
│               app.fullscreen = 0;    // Sortie plein écran
│               app_layout(&app);      // Recale 3 panneaux
│           } else if (!app_go_up(&app)) {
│               break;                 // ESC au initial_dir → QUIT
│           }
│       } else {
│           app_handle_key(&app, action);
│       }
│
│       if (app.quit_requested) break; // Clic droit au initial_dir
│       app_render(&app);              // Redessin complet
│   }
│
└─ 3. NETTOYAGE
    ├─ endwin()                        // Ferme ncurses
    ├─ destroy views (content, info, files, banner)
    ├─ dirlist_free(&dl)
    └─ if (startdir[0]) cwd_restore(startdir)
       // Retour répertoire lancement
```

---

## Gestion clavier — `read_action` + `keymap`

| Entrée brute | Traitement | KeyAction résultant |
| -------------- | ------------ | --------------------- |
| `ERR` (timeout) | — | `KEYACT_TICK` |
| `KEY_MOUSE` | `getmouse()` | `KEYACT_MOUSE` |
| `KEY_RESIZE` | — | `KEYACT_RESIZE` |
| `'\f'` (Ctrl-L) | `keymap_from_char` | `KEYACT_RESIZE` (redraw) |
| `KEY_UP`..`KEY_END` | — | `KEYACT_UP`..`KEYACT_END` |
| `'\n'` / `'\r'` | `keymap_from_char` | `KEYACT_ENTER` |
| `ESC` (seul, 50ms) | `timeout(50)` + `getch()==ERR` | `KEYACT_ESC` |
| `ESC [ A` / `ESC O A` | `keymap_decode(['[','A'],2)` | `KEYACT_UP` |
| `ESC [ B` / `ESC O B` | idem | `KEYACT_DOWN` |
| `ESC [ C/D` | idem | `KEYACT_RIGHT`/`LEFT` |
| `ESC [ H/F` | idem | `KEYACT_HOME`/`END` |
| `ESC [ 5 ~` | idem | `KEYACT_PPAGE` |
| `ESC [ 6 ~` | idem | `KEYACT_NPAGE` |
| `ESC h` / `ESC H` | `keymap_decode(['h'],1)` | `KEYACT_HEX` |
| `ESC t` / `ESC T` | idem | `KEYACT_TEXT` |
| `KEY_F(7)` / `ESC [ 18 ~` | `read_action` / `keymap_decode` | `KEYACT_SORT_NAME` |
| `KEY_F(8)` / `ESC [ 19 ~` | idem | `KEYACT_SORT_EXT` |
| `KEY_F(9)` / `ESC [ 20 ~` | idem | `KEYACT_SORT_SIZE` |
| `KEY_F(10)` / `ESC [ 21 ~` | `read_action` / `keymap_decode` | `KEYACT_SORT_DATE` |
| Autre | `keymap_from_char` | `KEYACT_NONE` |

> Les tris, le basculeur hex/texte et le quit sont surchargeables dans
> `~/.config/yas/yas.cfg` (section `[keys]`) via le module `keyconf`, lu
> au lancement par `app_run` ; les autres touches (navigation, aide, mouse)
> ne le sont pas.
> **Note** : `set_escdelay(50)` permet de distinguer ESC seul (50ms)
> des séquences d'échappement. `keypad(TRUE)` active la traduction
> ncurses des touches fonction (flèches, Home, End, PgUp, PgDn) et
> est requis pour la souris.

---

## Gestion actions — `app_handle_key`

```c
static void app_handle_key(App *app, KeyAction action)
{
    app_clear_error(app);
    int page = 1;
    int inner = view_inner_height(&app->files.view);
    if (inner > 0) page = inner;

    switch (action) {
    case KEYACT_MOUSE:      app_handle_mouse(app); break;

    case KEYACT_UP:
        app->fullscreen ? content_view_scroll(&app->content, -1)
                        : files_view_move(&app->files, -1);
        break;
    case KEYACT_DOWN:
        app->fullscreen ? content_view_scroll(&app->content, 1)
                        : files_view_move(&app->files, 1);
        break;
    case KEYACT_PPAGE:
        app->fullscreen ? content_view_scroll(&app->content, -page)
                        : files_view_move(&app->files, -page);
        break;
    case KEYACT_NPAGE:
        app->fullscreen ? content_view_scroll(&app->content, page)
                        : files_view_move(&app->files, page);
        break;
    case KEYACT_HOME:
        app->fullscreen ? (app->content.scroll = 0)
                        : files_view_set_selection(&app->files, 0);
        break;
    case KEYACT_END:
        app->fullscreen ? content_view_scroll_to_end(&app->content)
                        : files_view_set_selection(&app->files, dirlist_count(&app->dl) - 1);
        break;
    case KEYACT_ENTER:      app_enter_selected(app); break;
    case KEYACT_HEX:
    case KEYACT_TEXT:
        content_view_toggle_hex(&app->content);
        break;
    case KEYACT_MOUSE_TOGGLE:
        app->mouse_enabled = !app->mouse_enabled;
        if (app->mouse_enabled) mousemask(ALL_MOUSE_EVENTS, NULL);
        else mousemask(0, NULL);
        break;
    case KEYACT_SORT_NAME:
        dirlist_sort(&app->dl, SORT_NAME);
        files_view_set_selection(&app->files, files_view_selected(&app->files));
        break;
    case KEYACT_SORT_EXT:
        dirlist_sort(&app->dl, SORT_EXT);
        files_view_set_selection(&app->files, files_view_selected(&app->files));
        break;
    case KEYACT_SORT_SIZE:
        dirlist_sort(&app->dl, SORT_SIZE);
        files_view_set_selection(&app->files, files_view_selected(&app->files));
        break;
    case KEYACT_SORT_DATE:
        dirlist_sort(&app->dl, SORT_DATE);
        files_view_set_selection(&app->files, files_view_selected(&app->files));
        break;
    case KEYACT_HELP:
        help_view_toggle(&app->help);
        break;
    case KEYACT_RESIZE: {
        int rows, cols;
        getmaxyx(stdscr, rows, cols);
        app->last_rows = rows;
        app->last_cols = cols;
    }
        app_layout(app);
        clear();
        refresh();
        break;
    default: break;
    }
}
```

---

## Gestion souris — `app_handle_mouse`

```c
static void app_handle_mouse(App *app)
{
    MEVENT *m = &app->mouse;

    // Molette
    if (m->bstate & BUTTON4_PRESSED) {  // Wheel up
        app->fullscreen ? content_view_scroll(&app->content, -3)
                        : files_view_move(&app->files, -3);
        return;
    }
    if (m->bstate & BUTTON5_PRESSED) {  // Wheel down
        app->fullscreen ? content_view_scroll(&app->content, 3)
                        : files_view_move(&app->files, 3);
        return;
    }

    // Clic droit → comportement ESC
    if (m->bstate & (BUTTON3_CLICKED | BUTTON3_PRESSED |
                     BUTTON3_DOUBLE_CLICKED)) {
        if (app->fullscreen) {
            app->fullscreen = 0; app_layout(app);
        } else if (!app_go_up(app)) {
            app->quit_requested = 1;
        }
        return;
    }

    // Clic gauche (hors plein écran)
    if (!(m->bstate & (BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED)) ||
        app->fullscreen)
        return;

    // Vérifie clic dans zone liste (hors bordure)
    WINDOW *w = view_window(&app->files.view);
    int by, bx, h, ww;
    getbegyx(w, by, bx); getmaxyx(w, h, ww);
    if (m->y <= by || m->y >= by + h - 1 || m->x <= bx || m->x >= bx + ww - 1)
        return;

    int idx = files_view_index_at(&app->files, m->y - (by + 1));
    if (idx < 0) return;

    // Double-clic = ouvrir
    if (m->bstate & BUTTON1_DOUBLE_CLICKED) {
        files_view_set_selection(&app->files, idx);
        app_enter_selected(app);
        return;
    }

    // Clic simple : sélectionner ou ouvrir (2e clic sur même)
    int act = util_click_action(files_view_selected(&app->files), idx);
    if (act == 1)      app_enter_selected(app);           // Ouvrir
    else if (act == 0) files_view_set_selection(&app->files, idx); // Sélectionner
}
```

---

## États & Transitions

```text
DÉMARRAGE
    │
    ▼
VUE NORMALE (3 panneaux) ◄──────────────────────┐
    │                                           │
    ├─ ↑/↓/PgUp/PgDn/Home/End → navigation liste │
    ├─ n/e/s/d → tri nom/ext/taille/date       │
    ├─ Entrée sur DOSSIER   → chdir + reload    │
    ├─ Entrée sur FICHIER   → fullscreen = 1    │
    ├─ m / M                → activer/désactiver la souris
    ├─ ?                    → afficher/masquer l'aide
    ├─ ESC                  → masquer l'aide si ouverte, sinon app_go_up()
    │       └─ initial_dir → QUIT
    ├─ Clic droit           → comme ESC
    ├─ KEYACT_RESIZE        → app_layout + clear/refresh
    └─ KEYACT_TICK (1s)     → banner_render (horloge) + sync taille
    │
    ▼ (Entrée sur fichier)
PLEIN ÉCRAN (contenu sous bandeau)
    │
    ├─ ↑/↓/PgUp/PgDn        → content_view_scroll (±1/±page)
    ├─ Home/g               → scroll = 0
    ├─ End/G                → scroll = dernier
    ├─ Alt+H / Alt+T / h / t → toggle hex/texte
    ├─ m / M                → activer/désactiver la souris
    ├─ ?                    → afficher/masquer l'aide
    ├─ ESC                  → masquer l'aide si ouverte, sinon fullscreen = 0
    ├─ Clic droit           → comme ESC
    └─ KEYACT_RESIZE/TICK   → idem
```

---

## Nettoyage & Ressources

| Ressource | Libération |
| ----------- | ------------ |
| `DirList` | `dirlist_free(&app.dl)` |
| `Banner` | `banner_destroy()` → `delwin` |
| `FilesView` | `files_view_destroy()` → `view_destroy()` → `delwin` |
| `InfoView` | `info_view_destroy()` → `view_destroy()` |
| `ContentView` | `content_view_destroy()` → `view_destroy()` |
| `ncurses` | `endwin()` |
| `CWD` | `cwd_restore(startdir)` (si `startdir[0] != '\0'`) |

Toutes les allocations sont libérées, **aucune fuite mémoire**.

---

## Variables d'environnement / Locale

* `LC_ALL` / `LANG` : affecte `strcoll` (tri `entry`),
  `strftime` (horloge), `isprint` (hex)
* `TERM` : doit supporter ncurses (xterm-256color, linux, etc.)
* `~/.config/yas/yas.cfg` : mappings de touches (lu au lancement, jamais
  réécrit par l'application)
* `YAS_DEBUG_RESIZE` : uniquement debug ; journalise la taille du terminal
  dans `yas_debug.log` et sur stderr
