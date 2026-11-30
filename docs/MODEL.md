# Couche Modèle — Logique pure (sans ncurses)

Modules **testables unitairement** sans terminal. Aucune dépendance à ncurses
ni aux couches supérieures.

---

## Vue d'ensemble

| Module | Fichiers | Tests | Lignes | Couverture |
| -------- | ---------- | ------- | -------- | ------------ |
| `util` | `include/util.h`, `src/util.c` | `tests/test_util.c` (24) | 87 | 93% |
| `entry` | `include/entry.h`, `src/entry.c` | `tests/test_entry.c` (9) | ~130 | 81% |
| `layout` | `include/layout.h`, `src/layout.c` | `tests/test_layout.c` (3) | 30 | 96% |
| `keymap` | `include/keymap.h`, `src/keymap.c` | `tests/test_keymap.c` (19) | 35 | 100% |
| `keyconf` | `include/keyconf.h`, `src/keyconf.c` | `tests/test_keyconf.c` (6) | ~130 | 100% |
| `cwd` | `include/cwd.h`, `src/cwd.c` | `tests/test_cwd.c` (10) | 104 | 100% |

**Total** : 6 modules, 70 tests, ~500 lignes, **90.6% lignes**, **100% fonctions**

---

## `util` — Formatage & calculs réutilisables

**Rôle** : Helpers purs pour tailles, temps, mémoire, lignes d'entrée,
scrollbars, hex, clics.

### Types util

Aucun type exporté (fonctions uniquement).

### API util

```c
// Taille lisible : 512 → "512.0B", 1024 → "1.0K", 1536 → "1.5K"
void util_human_size(off_t sz, char *buf, size_t n);

// Temps : time_t → "YYYY-MM-DD HH:MM:SS" (locale)
void util_format_time(time_t t, char *buf, size_t n);

// Mémoire dispo : lit /proc/meminfo (MemAvailable)
// → "8.45 GB" ou "unknown"
void util_mem_available(char *buf, size_t n);

// Ligne entrée : "nom              1.2K  2026-11-30 10:30:45"
// name_w = largeur colonne nom ; taille = "<dir>" si dossier
void util_format_entry_line(const char *name, off_t size, int is_dir,
                            time_t ctime, char *buf, size_t n, int name_w);

// Scroll clamp : nouveau offset = current + delta (min 0)
int util_scroll_clamp(int current, int delta);

// Hex dump 16 octets :
// "00000000 │ 41 42 43 44 45 46 47 48 - 49 4A 4B 4C 4D 4E 4F 50 │ ABCDEFGHIJKLMNOP"
void util_format_hex_line(const unsigned char *data, size_t len,
                          unsigned long offset, char *buf, size_t n);

// Scrollbar : calcule thumb size & position
// total = nb items, inner = lignes visibles, scroll = offset courant
void util_scrollbar(int total, int inner, int scroll, int *thumb, int *pos);

// Glyphes scrollbar : Unicode (░/▓) si wide, ASCII (#/|) sinon
void util_scrollbar_chars(int wide, wchar_t *track, wchar_t *thumb);

// Index visible → index liste (scroll + rel_row), -1 si hors bornes
int util_index_at(int scroll, int rel_row, int count);

// Décision clic : 0=sélectionner, 1=ouvrir (double-clic), 2=ignorer
int util_click_action(int selected, int clicked);
```

### Tests util

`tests/test_util.c` — 24 tests couvrant :
human_size (0, B, K, M, arrondi), format_time, mem_available,
format_entry_line (file/dir), scroll_clamp (up/down/floor),
hex_line (printable/non-printable), scrollbar (full/top/bottom),
scrollbar_chars (wide/narrow), index_at (middle/out_of_range),
click_action (select/open/ignore).

---

## `entry` — Modèle répertoire en mémoire

**Rôle** : Liste triée d'entrées (`DirList`) avec métadonnées,
chargement `opendir`/`stat`.

### Types entry

```c
typedef struct {
    char   name[256];    // Nom fichier (ex: "README.md")
    char   path[1024];   // Chemin complet (ex: /home/user/README.md)
    off_t  size;         // Taille en octets (0 si dossier)
    time_t ctime;        // Heure de changement (stat.st_ctime)
    int    is_dir;       // 1 = dossier, 0 = fichier
} Entry;

typedef enum {
    SORT_NAME = 0,   // Par nom (défaut, touche F7)
    SORT_EXT,        // Par extension (touche F8)
    SORT_SIZE,       // Par taille (touche F9)
    SORT_DATE        // Par date de modification (touche 'd')
} SortMode;

typedef struct {
    Entry *items;        // Tableau dynamique
    int    count;        // Total entrées
    int    dir_count;    // Nb dossiers
    SortMode sort_mode;  // Mode de tri courant
} DirList;
```

### API entry

```c
// Charge + trie le répertoire path (tri par nom par défaut)
// (exit(EXIT_FAILURE) si erreur open/alloc)
void dirlist_load(DirList *dl, const char *path);

// Libère la mémoire
void dirlist_free(DirList *dl);

// Accesseurs
int dirlist_count(const DirList *dl);       // Nb total entrées
int dirlist_dir_count(const DirList *dl);   // Nb dossiers
const Entry *dirlist_get(const DirList *dl, int index); // NULL si hors bornes
SortMode dirlist_sort_mode(const DirList *dl); // Mode de tri courant

// Re-trie selon le mode (les dossiers restent d'abord)
void dirlist_sort(DirList *dl, SortMode mode);
```

### Détails implémentation entry

* **Tri** : `qsort` avec `cmp_entry` → dossiers d'abord (`is_dir` desc),
  puis `strcoll` (locale-aware)
* **`.` ignoré**, `..` ajouté (sauf à `/` racine)
* **Allocation** : `calloc(64)` → `realloc` ×2 si plein
* **Erreurs** : `stat` échoue → size=0, ctime=now, is_dir=0
* **Modes de tri** : nom (défaut), extension, taille, date.
  Les dossiers restent toujours en tête de liste.

### Tests entry

`tests/test_entry.c` — 9 tests : load basique, tri dossiers premiers,
`..` présent/absent, get hors bornes, free,
**tri par défaut (nom), tri par extension, tri par taille, tri par date**.

---

## `layout` — Géométrie terminal pure

**Rôle** : Découpe un rectangle `rows × cols` en zones fixes
pour bandeau + 3 vues.

### Type layout

```c
typedef struct {
    int rows;      // Hauteur terminal
    int cols;      // Largeur terminal
    int banner_h;  // = 1 (toujours)
    int left_w;    // Largeur panneau gauche (40% borné [1, cols])
    int right_w;   // Largeur panneau droit (reste)
    int rtop_h;    // Hauteur haut-droite (1/3 usable, min 1)
    int rbot_h;    // Hauteur bas-droite (reste, min 1)
} Layout;
```

### API layout

```c
// Calcule le layout depuis dimensions terminal
// Garantit : toutes dimensions ≥ 1 (newwin jamais NULL)
void layout_compute(Layout *l, int rows, int cols);
```

### Algorithme layout

```text
banner_h = 1
usable   = rows - 1 (min 1)

left_w  = cols * 2 / 5        // 40%
left_w  = clamp(left_w, 1, cols)
right_w = cols - left_w       // ≥ 1

rtop_h  = usable / 3          // 1/3
rtop_h  = max(rtop_h, 1)
rbot_h  = usable - rtop_h     // ≥ 1
```

### Tests layout

`tests/test_layout.c` — 3 tests : 80×24 standard, terminal petit (1×1),
terminal étroit.

---

## `keymap` — Décodage séquences d'échappement

**Rôle** : Traduit octets bruts post-ESC en `KeyAction` neutres (sans ncurses).

### Type keymap

```c
typedef enum {
    KEYACT_NONE = 0,
    KEYACT_UP, KEYACT_DOWN, KEYACT_LEFT, KEYACT_RIGHT,
    KEYACT_PPAGE, KEYACT_NPAGE,
    KEYACT_HOME, KEYACT_END,
    KEYACT_ESC, KEYACT_ENTER,
    KEYACT_HEX, KEYACT_TEXT,      // Alt+H / Alt+T
    KEYACT_RESIZE, KEYACT_TICK, KEYACT_MOUSE,
    KEYACT_MOUSE_TOGGLE,          // F12
    KEYACT_SORT_NAME,             // F7
    KEYACT_SORT_EXT,              // F8
    KEYACT_SORT_SIZE,             // F9
    KEYACT_SORT_DATE              // 'd'
} KeyAction;
```

### API keymap

```c
// Décode séquences post-ESC : ESC [ A, ESC O B, ESC [ 5 ~,
// ESC [ H/F, ESC h/t
// seq[0..len-1] = octets après ESC ; len==0 → ESC seul
KeyAction keymap_decode(const int *seq, int len);

// Caractère simple : '\n'/'\r' → ENTER, sinon NONE
KeyAction keymap_from_char(int ch);
```

### Séquences supportées keymap

| Séquence brute | KeyAction |
| ---------------- | ----------- |
| `ESC [ A` / `ESC O A` | `UP` |
| `ESC [ B` / `ESC O B` | `DOWN` |
| `ESC [ C` / `ESC O C` | `RIGHT` |
| `ESC [ D` / `ESC O D` | `LEFT` |
| `ESC [ H` / `ESC O H` | `HOME` |
| `ESC [ F` / `ESC O F` | `END` |
| `ESC [ 5 ~` | `PPAGE` (Page Up) |
| `ESC [ 6 ~` | `NPAGE` (Page Down) |
| `ESC [ 18 ~` | `SORT_NAME` (F7) |
| `ESC [ 19 ~` | `SORT_EXT` (F8) |
| `ESC [ 20 ~` | `SORT_SIZE` (F9) |
| `d` / `D` | `SORT_DATE` (touche date) |
| `ESC [ 24 ~` | `MOUSE_TOGGLE` (F12) |
| `ESC h` / `ESC H` | `HEX` (Alt+H) |
| `ESC t` / `ESC T` | `TEXT` (Alt+T) |
| `ESC` seul (len=0) | `ESC` |

### Tests keymap

`tests/test_keymap.c` — 19 tests : toutes flèches (CSI/SS3),
Home/End, Page Up/Down, Alt+H/T, ESC seul, caractères simples,
**F7/F8/F9/d (tri)** et F12.

---

## `keyconf` — Mapping de touches configurable

**Rôle** : Lecture du fichier `~/.config/yas/yas.cfg` (section `[keys]`)
pour surcharger les mappings de touches par défaut. Sans ncurses, donc
testable unitairement.

### Types keyconf

```c
typedef struct {
    KeyAction simple[256];   /* par caractere simple ('d', '\n', ...) */
    KeyAction fkey[16];      /* par touche fonction F1..F15 */
    KeyAction escape;        /* par ESC seul */
    char csi_seqs[8][16];    /* sequences post-ESC configurees (ex: "[A") */
    KeyAction csi_actions[8];
    int csi_count;
} KeyMap;
```

### API keyconf

```c
// Remplit km avec les mappings par défaut de yas
void keyconf_defaults(KeyMap *km);

// Charge ~/.config/yas/yas.cfg (section [keys]) et surcharge les defaults
int keyconf_load(KeyMap *km);

// Recherche par touche simple, touche fonction, ESC ou sequence CSI
KeyAction keyconf_lookup_simple(const KeyMap *km, int ch);
KeyAction keyconf_lookup_fkey(const KeyMap *km, int n);
KeyAction keyconf_lookup_escape(const KeyMap *km);
KeyAction keyconf_lookup_csi(const KeyMap *km, const char *seq);
```

### Format du fichier ~/.config/yas/yas.cfg

```ini
[keys]
sort_name = F7
sort_ext  = F8
sort_size = F9
sort_date = d
quit      = ESC
```

Les valeurs supportées sont :

* `F1`..`F15` pour une touche fonction
* `ESC` pour la touche Echap seule
* une lettre simple (ex: `d`) pour une touche alphanumérique
* `[A`, `[18~`, etc. pour une séquence post-ESC (CSI/SS3)

### Tests keyconf

`tests/test_keyconf.c` — 6 tests : mappings par défaut, surcharge
sort_date, surcharge touche fonction, surcharge ESC, fichier absent,
surcharge séquence CSI.

---

## `cwd` — Sauvegarde/Restauration répertoire courant + config

**Rôle** : Permet à `app` de restaurer le répertoire de lancement à la sortie,
et de persister le dernier répertoire visité + taille fenêtre entre sessions
(`~/.config/yas/yas.cfg`).

### API cwd

```c
// Sauvegarde CWD dans buf (getcwd).
// Retourne 0 si OK, -1 si erreur.
int cwd_save(char *buf, size_t n);

// Restaure CWD depuis buf (chdir).
// Retourne 0 si OK, -1 si erreur.
int cwd_restore(const char *buf);

// Charge last_dir depuis ~/.config/yas/config.
// Retourne 0 si trouvé (dir copié dans buf), -1 si absent/erreur.
int cwd_load_last_dir(char *buf, size_t n);

// Sauvegarde last_dir dans ~/.config/yas/config.
// Crée le répertoire ~/.config/yas si nécessaire.
// Retourne 0 si OK, -1 si erreur.
int cwd_save_last_dir(const char *dir);

// Charge last_rows/last_cols depuis ~/.config/yas/config.
// Retourne 0 si trouvé (valeurs définies), -1 si absent/erreur.
int cwd_load_win_size(int *rows, int *cols);

// Sauvegarde last_rows/last_cols dans ~/.config/yas/config.
// Préserve last_dir existant. Valide rows>0, cols>0.
// Retourne 0 si OK, -1 si erreur.
int cwd_save_win_size(int rows, int cols);
```

### Utilisation dans `app` cwd

```c
char startdir[1024];
cwd_save(startdir, sizeof(startdir));  // Au démarrage

// Chargement config : argv[1] > last_dir > "."
char config_dir[1024];
int have_config = cwd_load_last_dir(config_dir, sizeof(config_dir)) == 0;
const char *target = (argv[1] && *argv[1]) ? argv[1] : (have_config ? config_dir : ".");

// Restauration taille fenêtre (best-effort, terminal peut ignorer)
int rows, cols;
if (cwd_load_win_size(&rows, &cols) == 0)
    printf("\033[8;%d;%dt", rows, cols);  // Demande resize terminal

// ... navigation, chdir multiples ...

// À la sortie : sauvegarde last_dir + taille fenêtre + restauration startdir
cwd_save_last_dir(app.curdir);          // Persistance session
cwd_save_win_size(app.last_rows, app.last_cols);  // Persistance taille fenêtre
cwd_restore(startdir);                   // Retour répertoire lancement
```

### Tests cwd

`tests/test_cwd.c` — 10 tests : save/restore roundtrip,
buffer trop petit, chemin invalide, config roundtrip, config manquant, save vide,
win size roundtrip, win size missing, win size invalide, win size preserve dir.

---

## Lancer les tests

```bash
# Tous les tests (48)
make test

# Un module spécifique
./build/test/test_util
./build/test/test_entry
./build/test/test_keymap
./build/test/test_layout
./build/test/test_cwd

# Couverture détaillée
make coverage
```

---

## Principes de test (AAA pattern)

Chaque test dans `tests/test_*.c` suit le patron **Arrange/Act/Assert**
avec commentaires explicites :

```c
TEST(test_util_human_size_kilobytes)
{
    /* Given a human readable buffer */
    char b[16];

    /* When formatting 1024 bytes */
    util_human_size(1024, b, sizeof b);

    /* Then it is rendered as "1.0K" */
    CHECK_STR(b, "1.0K");
}
```

* **1 TEST = 1 scénario** (un Given/When/Then)
* Framework maison `tests/support/test.h` (pas de dépendance externe)
* Seuls les modules **sans ncurses** sont testés
