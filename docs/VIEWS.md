# Couche Vues — IHM ncurses

Chaque vue encapsule une fenêtre ncurses (`WINDOW*`) et son contenu.
**Cycle de vie uniforme** :
`create` (allocation) → `resize` (détruit + recrée géométrie) →
`render` (dessin) → `destroy` (libération).

Toutes les vues dépendent de `view.h` (base) et du modèle (données read-only).
Aucune vue ne connaît les autres.

---

## `view` — Fenêtre bordée + titre (base)

**Rôle** : Abstraction commune pour fenêtres ncurses bordées avec titre en colonne 2.

### Type view

```c
typedef struct {
    WINDOW *win;
    int     height;
    int     width;
} View;
```

### API view

```c
void view_create(View *v, int h, int w, int y, int x);   // newwin(h,w,y,x)
void view_destroy(View *v);                               // delwin si non NULL
void view_draw_frame(View *v, const char *title);         // box() + titre en colonne 2, bold
int  view_inner_height(const View *v);                    // height - 2
int  view_inner_width(const View *v);                     // width - 2
WINDOW *view_window(const View *v);                       // Accès WINDOW* brut
void view_add_glyph(View *v, int y, int x, wchar_t g);    // Wide-char si dispo, fallback ASCII
```

### Détails view

* Robuste à `win == NULL` (no-op)
* `view_add_glyph` utilise `ncursesw` (`setcchar`/`mvwadd_wch`) si
  `YAS_WIDE=1`, sinon `mvwaddch`
* Titre affiché sur la bordure haute (ligne 0, col 2) en `A_BOLD`

---

## `banner` — Bandeau supérieur (1 ligne, sans bordure)

**Rôle** : Barre d'état full-width en vidéo inversée :
gauche = "Files in {dir}", droite = horloge.

### Type banner

```c
typedef struct {
    WINDOW *win;
    int     height;  // = 1
    int     width;
} Banner;
```

### API banner

```c
void banner_create(Banner *b, int h, int w, int y, int x);   // h=1
void banner_destroy(Banner *b);
void banner_resize(Banner *b, int h, int w, int y, int x);   // destroy + create
void banner_render(Banner *b, const char *left, const char *right);
```

### Détails banner

* `left` aligné gauche, `right` aligné droite (tronqué si débordement)
* Fond `A_REVERSE` sur toute la largeur (`mvwhline` espaces)
* `wrefresh` immédiat après dessin
* Utilisé par `app_render_banner()` :
  gauche = `" Files in " + curdir`, droite = `strftime("%Y-%m-%d %H:%M:%S ")`
* Rafraîchi chaque seconde via `KEYACT_TICK` (timeout 1000ms)

## `status` — Barre d'état inférieure (footer)

**Rôle** : Barre d'état full-width en bas, toujours visible (même en plein
écran). Affiche à gauche le nom du panel + mode de tri + nombre d'entrées,
et à droite les raccourcis utiles.

### Type status

```c
typedef struct {
    WINDOW *win;
    int     height;  // = 1
    int     width;
} Status;
```

### API status

```c
void status_create(Status *s, int h, int w, int y, int x);   // h=1
void status_destroy(Status *s);
void status_resize(Status *s, int h, int w, int y, int x);   // destroy + create
void status_render(Status *s, const char *left, const char *right);
void status_format_error(char *buf, size_t n, const char *path, int err);
```

### Détails status

* `left` = `"Fichiers | tri: nom|ext|taille|date | N entrées"` (aligné gauche)
* `right` = raccourcis aligné droite : normal `"?: aide  Alt+H/Alt+T: Hex/Text  Enter: ouvrir  q: quitter"`,
  plein écran `"?: aide  Alt+H/Alt+T: Hex/Text  Esc/q: retour"`,
  erreur `"q: quitter  ?: aide"`
* Fond `A_REVERSE` sur toute la largeur (`mvwhline` espaces)
* `wrefresh` immédiat après dessin
* Placée à la dernière ligne (`y = rows - 1`) par `app_layout` ; le footer
  réserve 1 ligne (`Layout.footer_h`) et les vues n'en courent pas
* Utilisée par `app_render` (plein écran et vue multi-panels) via
  `app_render_status()` dans `app.c`
* `status_format_error()` produit le message
  `"Erreur: impossible d'ouvrir '<path>': <strerror>"` utilisé par
  `app_set_error()` quand une navigation ou un rechargement échoue

---

## `files_view` — Panneau gauche : liste scrollable

**Rôle** : Affiche `DirList` avec sélection, défilement, scrollbar.

### Type files_view

```c
typedef struct {
    View          view;           // Base (fenêtre bordée, sans titre)
    const DirList *dl;            // Pointeur vers données (modèle entry)
    int           selected;       // Index sélectionné [0, count-1]
    int           scroll;         // Offset défilement (1ère ligne visible)
} FilesView;
```

### API files_view

```c
void files_view_create(FilesView *fv, int h, int w, int y, int x);
void files_view_destroy(FilesView *fv);
void files_view_resize(FilesView *fv, int h, int w, int y, int x);
    // destroy+create+clamp

void files_view_set_dir(FilesView *fv, const DirList *dl);
    // Bind + reset sélection/scroll

void files_view_move(FilesView *fv, int delta);
    // Déplace sélection + clamp + auto-scroll
void files_view_set_selection(FilesView *fv, int index);
    // Jump direct + clamp

void files_view_render(FilesView *fv);
    // Dessine liste + scrollbar

int files_view_selected(const FilesView *fv);
    // Index sélectionné ou -1 si vide
int files_view_index_at(const FilesView *fv, int rel_row);
    // Index à ligne visible (0-based), -1 si hors bornes
```

### Détails rendu files_view

* **Pas de titre** (porté par le bandeau)
* `view_draw_frame(view, "")` → cadre seul
* Lignes : `util_format_entry_line(name, size, is_dir, ctime, line,
  sizeof(line), name_w)`
  * `name_w = inner_width - 30` (réservé pour " taille  date")
  * Sélection → `A_REVERSE` sur toute la ligne interne
* **Scrollbar verticale** (colonne `inner_width`, lignes 1..inner_height)
  * `util_scrollbar(count, inner_height, scroll, &thumb, &pos)`
  * Glyphes : `util_scrollbar_chars(YAS_WIDE, &track, &thumb)` →
    Unicode `░`/`▓` ou ASCII `#`/`|`
* `clamp()` interne : maintient `selected` dans `[0, count-1]`,
  `scroll` suit la sélection

### Interaction souris files_view (via `app_handle_mouse`)

* Molette : `files_view_move(fv, ±3)`
* Clic gauche dans zone liste : `files_view_index_at()` →
  `util_click_action()` → sélection ou ouverture

---

## `info_view` — Panneau haut-droite : résumé répertoire

**Rôle** : Affichage statique non interactif : version, compteurs, mémoire.

### Type info_view

```c
typedef struct {
    View view;   // Fenêtre bordée avec titre "yas version"
} InfoView;
```

### API info_view

```c
void info_view_create(InfoView *iv, int h, int w, int y, int x);
void info_view_destroy(InfoView *iv);
void info_view_resize(InfoView *iv, int h, int w, int y, int x);
void info_view_render(InfoView *iv, const DirList *dl);
```

### Détails rendu info_view

* Titre : `"yas version"` (colonne 2, bold via `view_draw_frame`)
* Contenu (ligne 1+) :

  ```text
  yas version <version>
  Files in dir : 42
  Directories  : 12
  Mem available: 8.45 GB
  ```

* `util_mem_available()` pour la mémoire
* `dirlist_count()` / `dirlist_dir_count()` pour les compteurs

---

## `content_view` — Panneau bas-droite : prévisualisation fichier

**Rôle** : Affiche contenu fichier sélectionné (texte ou hexadécimal),
avec défilement et scrollbar. Supporte **plein écran**.

### Type content_view

```c
typedef struct {
    View view;
    int  scroll;    // Offset lignes (texte) ou rangées (hex)
    int  hexmode;   // 0 = texte, 1 = hexadécimal
} ContentView;
```

### API content_view

```c
void content_view_create(ContentView *cv, int h, int w, int y, int x);
void content_view_destroy(ContentView *cv);
void content_view_resize(ContentView *cv, int h, int w, int y, int x);

void content_view_scroll(ContentView *cv, int delta);
    // scroll clampé (min 0)
void content_view_set_hex(ContentView *cv, int hex);
    // 0/1 + reset scroll
void content_view_toggle_hex(ContentView *cv);
    // Flip + reset scroll

void content_view_render(ContentView *cv, const Entry *sel);
    // sel = NULL → "(no selection)"
```

### Détails rendu content_view

* Titre : `"View Window"` (via `view_draw_frame`)
* **Placeholders** si `sel` NULL / dossier / erreur open :
  * `sel == NULL` → `"(no selection)"`
  * `sel->is_dir` → `"(directory)"`
  * non regular (`stat`/FIFO/socket...) → `"(not a regular file)"`
  * `fopen` échoue → `"(cannot open file)"`
* **Mode texte** (`hexmode=0`) :
  * `getline()` lecture fichier, skip `scroll` premières lignes
  * Affiche jusqu'à `inner_height` lignes, tronqué à `inner_width`
  * `total` = nb lignes fichier (pour scrollbar)
* **Mode hexadécimal** (`hexmode=1`) :
  * Lecture blocs 16 octets (`fread(buf, 1, 16, f)`)
  * Skip `scroll` rangées
  * Format par `util_format_hex_line(buf, n, offset, line, sizeof(line))`
  * Séparateur ASCII `|` entre les zones adresse / hex / texte (pas de
    wide-char)
  * `total` = `(size + 15) / 16` rangées (pour scrollbar)
* **Scrollbar** identique à `files_view` (colonne `inner_width`)
* **Cache** : le contenu n'est relu que si le chemin, la taille, la mtime,
  le mode hex, le scroll ou la géométrie changent ; un changement de
  sélection réinitialise le scroll et le cache.
* **Plein écran** : géré par `app` → `content_view_resize` sur tout
  l'espace sous bandeau

### Interaction clavier/souris content_view (via `app_handle_key` / `app_handle_mouse`)

| Action | Texte | Hex |
| -------- | ------- | ----- |
| `↑`/`↓` ou `k`/`j` | `scroll ±1` | `scroll ±1` |
| `PgUp`/`b`/`B` ou `PgDn`/`f`/`F`/espace | `scroll ±page` | `scroll ±page` |
| `Home`/`g` | `scroll = 0` | `scroll = 0` |
| `End`/`G` | `scroll = dernier` | `scroll = dernier` |
| `Alt+H`/`h` ou `Alt+T`/`t` | -> hex | -> texte |
| `m`/`M` | toggle souris | toggle souris |
| Molette | `scroll ±3` | `scroll ±3` |

En vue liste, `↑`/`↓` déplacent la sélection et `Home`/`End` sélectionnent
le premier/dernier élément ; en plein écran, `Home`/`g` remonte au début et
`End`/`G` descend en fin (`content_view_scroll_to_end`).

---

## Gestionnaire `view.h` — Détection ncursesw

```c
#if defined(__has_include)
#  if __has_include(<ncursesw/ncurses.h>)
#    define NCURSES_WIDECHAR 1
#    include <ncursesw/ncurses.h>
#    define YAS_WIDE 1
#  else
#    include <ncurses.h>
#    define YAS_WIDE 0
#  endif
#else
#  include <ncurses.h>
#  define YAS_WIDE 0
#endif
```

* `YAS_WIDE` utilisé par `view_add_glyph`, `util_scrollbar_chars`,
  `content_view_render` (hex)
* Permet compilation sur systèmes sans `ncursesw` (fallback ASCII)

---

## `help_view` — Fenêtre d'aide (overlay)

**Rôle** : Affiche la liste des raccourcis clavier et la taille du
terminal dans une fenêtre bordée par-dessus les vues. Toggle par la touche
`?` (plus de F1).

### Type help_view

```c
typedef struct {
    View view;   /* fenêtre bordée avec titre "Aide" */
    int visible; /* 1 si l'aide est affichée, 0 sinon */
} HelpView;
```

### API help_view

```c
void help_view_create(HelpView *hv, int h, int w, int y, int x);
void help_view_destroy(HelpView *hv);
void help_view_resize(HelpView *hv, int h, int w, int y, int x);
void help_view_show(HelpView *hv);
void help_view_hide(HelpView *hv);
int  help_view_is_visible(const HelpView *hv);
void help_view_toggle(HelpView *hv);
void help_view_render(HelpView *hv, int rows, int cols);
```

### Détails help_view

* Créé caché (`visible = 0`), affiché sur `help_view_show()` /
  `help_view_toggle()`
* `render()` ne dessine que si `visible` est vrai
* Titre : `"Aide"` (colonne 2, bold via `view_draw_frame`)
* Liste des raccourcis (touche → action) sur les lignes intérieures
* Dernière ligne intérieure : `"Taille terminal : <cols> x <rows>"` en bold
* Robuste à `win == NULL`, pas de fuite mémoire (`destroy` appelle `delwin`)

---

## `utf8_console` — Conversion UTF-8 vers la code page console (Windows)

**Rôle** : Convertit des chaînes UTF-8 vers la code page de la console
sous Windows (`CP_ACP`) pour un affichage correct des accents. Sous Unix,
la chaîne est copiée telle quelle.

### API utf8_console

```c
int yas_utf8_to_console(const char *utf8, char *out, size_t out_sz);
void yas_add_utf8_str(void *win, int y, int x, const char *utf8);
void yas_print_utf8(void *win, int y, int x, const char *fmt, ...)
    __attribute__((format (printf, 4, 5)));
```

### Détails utf8_console

* `yas_utf8_to_console()` : sous Windows, convertit UTF-8 → wide char
  (`MultiByteToWideChar`, CP_UTF8) puis wide char → code page console
  (`WideCharToMultiByte`, CP_ACP). Sous Unix, copie directe.
  Implémentée dans `src/platform.c`.
* `yas_add_utf8_str()` / `yas_print_utf8()` : équivalents de
  `mvwaddnstr` / `mvwprintw` avec conversion UTF-8 intégrée.
  Implémentées dans `src/help_view.c`.
* Il n'existe pas de `src/utf8_console.c` : `utf8_console` est une API
  agrégée (`include/utf8_console.h`), pas un fichier source dédié.
* Utilisées par les vues (`view`, `banner`, `files_view`, `info_view`,
  `content_view`, `help_view`, `status`) via `yas_print_utf8`.
* Robuste à `win == NULL`, pas d'allocation dynamique (`yas_add_utf8_str`
  et `yas_print_utf8` utilisent des buffers statiques).

---

## Résumé API vues

| Vue | Create | Destroy | Resize | Render | Spécifique |
| ----- | -------- | --------- | -------- | -------- | ------------ |
| `view` | ✅ | ✅ | ❌ | `draw_frame` | `inner_h/w`, `window`, `add_glyph` |
| `banner` | ✅ | ✅ | ✅ | `render(left,right)` | — |
| `files_view` | ✅ | ✅ | ✅ | ✅ | `set_dir`, `move`, `set_sel`, `selected`, `index_at` |
| `info_view` | ✅ | ✅ | ✅ | ✅ | `render(DirList*)` |
| `content_view` | ✅ | ✅ | ✅ | ✅ | `scroll`, `set_hex`, `toggle_hex` |
| `help_view` | ✅ | ✅ | ✅ | ✅ | `show`, `hide`, `toggle`, `is_visible`, `render(rows,cols)` |

Toutes les vues : **robustes à `win == NULL`**,
**pas de fuite mémoire** (`destroy` appelle `delwin`).

---

## Tests unitaires avec le stub ncurses

Les vues ncurses sont désormais testables unitairement via le **stub ncurses**
(`tests/support/ncurses_stub.*` et `tests/support/stub_ncurses/ncurses.h`),
qui remplace les appels ncurses réels par des doubles sans terminal.

| Module | Fichiers | Tests | Fichier de test |
| ------ | -------- | ----- | --------------- |
| `view` | `include/view.h`, `src/view.c` | 5 | `tests/test_view.c` |
| `banner` | `include/banner.h`, `src/banner.c` | 3 | `tests/test_banner.c` |
| `files_view` | `include/files_view.h`, `src/files_view.c` | 5 | `tests/test_files_view.c` |
| `info_view` | `include/info_view.h`, `src/info_view.c` | 3 | `tests/test_info_view.c` |
| `content_view` | `include/content_view.h`, `src/content_view.c` | 24 | `tests/test_content_view.c` |
| `help_view` | `include/help_view.h`, `src/help_view.c` | 5 | `tests/test_help_view.c` |
| `status` | `include/status.h`, `src/status.c` | 4 | `tests/test_status.c` |
| UTF-8 helpers (`include/utf8_console.h`, impl. ailleurs) | — | 5 | `tests/test_utf8_console.c` |

Chaque test suit le patron AAA (`Given`/`When`/`Then`) et utilise :

* `ncurses_stub_reset()` / `ncurses_stub_set_size()` pour l'arrangement
* `initscr()` / `endwin()` pour le cycle de vie du stub
* `ncurses_stub_window_line()` / `ncurses_stub_stdscr_line()` pour vérifier le rendu

Le stub est compilé en bibliothèque statique (`ncurses_stub`) et lié aux
exécutables de test des vues. L'en-tête `tests/support/stub_ncurses/ncurses.h`
est placé en premier dans l'ordre des `-I` afin que `<ncurses.h>` et
`<ncursesw/ncurses.h>` résolvent vers le stub.
