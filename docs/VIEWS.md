# Couche Vues — IHM ncurses

Chaque vue encapsule une fenêtre ncurses (`WINDOW*`) et son contenu.
**Cycle de vie uniforme** :
`create` (allocation) → `resize` (détruit + recrée géométrie) →
`render` (dessin) → `destroy` (libération).

Toutes les vues dépendent de `view.h` (base) et du modèle (données read-only).
Aucune vue ne connaît les autres.

---

## `view` — Fenêtre bordée + titre (base)

**Rôle** : Abstraction commune pour fenêtres ncurses bordées avec titre centré.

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
void view_draw_frame(View *v, const char *title);         // box() + titre centré bold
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
gauche = "Files in <dir>", droite = horloge.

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

* Titre : `"yas version"` (centré en bold via `view_draw_frame`)
* Contenu (ligne 1+) :

  ```text
  yas version 1.0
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
  * `fopen` échoue → `"(cannot open file)"`
* **Mode texte** (`hexmode=0`) :
  * `getline()` lecture fichier, skip `scroll` premières lignes
  * Affiche jusqu'à `inner_height` lignes, tronqué à `inner_width`
  * `total` = nb lignes fichier (pour scrollbar)
* **Mode hexadécimal** (`hexmode=1`) :
  * Lecture blocs 16 octets (`fread(buf, 1, 16, f)`)
  * Skip `scroll` rangées
  * Format par `util_format_hex_line(buf, n, offset, line, sizeof(line))`
  * Séparateur `│` (U+2502) dessiné en wide-char si `YAS_WIDE`
  * `total` = `(size + 15) / 16` rangées (pour scrollbar)
* **Scrollbar** identique à `files_view` (colonne `inner_width`)
* **Plein écran** : géré par `app` → `content_view_resize` sur tout
  l'espace sous bandeau

### Interaction clavier/souris content_view (via `app_handle_key` / `app_handle_mouse`)

| Action | Texte | Hex |
| -------- | ------- | ----- |
| `↑`/`↓` | `scroll ±1` | `scroll ±1` |
| `PgUp`/`PgDn` | `scroll ±page` | `scroll ±page` |
| `Home` | `scroll = 0` | `scroll = 0` |
| `Alt+H` | → hex | (déjà hex) |
| `Alt+T` | (déjà texte) | → texte |
| Molette | `scroll ±3` | `scroll ±3` |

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

## Résumé API vues

| Vue | Create | Destroy | Resize | Render | Spécifique |
| ----- | -------- | --------- | -------- | -------- | ------------ |
| `view` | ✅ | ✅ | ❌ | `draw_frame` | `inner_h/w`, `window`, `add_glyph` |
| `banner` | ✅ | ✅ | ✅ | `render(left,right)` | — |
| `files_view` | ✅ | ✅ | ✅ | ✅ | `set_dir`, `move`, `set_sel`, `selected`, `index_at` |
| `info_view` | ✅ | ✅ | ✅ | `render(DirList*)` | — |
| `content_view` | ✅ | ✅ | ✅ | `render(Entry*)` | `scroll`, `set_hex`, `toggle_hex` |

Toutes les vues : **robustes à `win == NULL`**,
**pas de fuite mémoire** (`destroy` appelle `delwin`).
