# Couche Modèle — Logique pure (sans ncurses)

Modules **testables unitairement** sans terminal. Aucune dépendance à ncurses
ni aux couches supérieures.

---

## Vue d'ensemble

| Module | Fichiers | Tests |
| ------ | -------- | ----- |
| `util` | `include/util.h`, `src/util.c` | `tests/test_util.c` (31) |
| `entry` | `include/entry.h`, `src/entry.c` | `tests/test_entry.c` (21) |
| `layout` | `include/layout.h`, `src/layout.c` | `tests/test_layout.c` (4) |
| `keymap` | `include/keymap.h`, `src/keymap.c` | `tests/test_keymap.c` (24) |
| `keyconf` | `include/keyconf.h`, `src/keyconf.c` | `tests/test_keyconf.c` (13) |
| `cwd` | `include/cwd.h`, `src/cwd.c` | `tests/test_cwd.c` (14) |
| `platform` | `include/platform.h`, `src/platform.c` | `tests/test_platform.c` (13) |
| `main` | `include/main.h`, `src/main.c` | `tests/test_main.c` (10) |

**Total modèle** : 8 modules, 130 tests (sans ncurses).

## Vues ncurses — testées via le stub

| Module | Fichiers | Tests | Fichier de test |
| ------ | ---------- | ------- | --------------- |
| `view` | `include/view.h`, `src/view.c` | 5 | `tests/test_view.c` |
| `banner` | `include/banner.h`, `src/banner.c` | 3 | `tests/test_banner.c` |
| `files_view` | `include/files_view.h`, `src/files_view.c` | 5 | `tests/test_files_view.c` |
| `info_view` | `include/info_view.h`, `src/info_view.c` | 3 | `tests/test_info_view.c` |
| `content_view` | `include/content_view.h`, `src/content_view.c` | 24 | `tests/test_content_view.c` |
| `help_view` | `include/help_view.h`, `src/help_view.c` | 5 | `tests/test_help_view.c` |
| `status` | `include/status.h`, `src/status.c` | 4 | `tests/test_status.c` |
| UTF-8 helpers (`yas_utf8_to_console` dans `platform.c`, `yas_add_utf8_str`/`yas_print_utf8` dans `help_view.c`) | `include/utf8_console.h` | 5 | `tests/test_utf8_console.c` |

**Total vues/helpers** : 8 modules, 54 tests via le stub ncurses.

**Total projet** : 130 tests modèle + 54 tests vues/helpers (stub) + 12 tests
d'intégration `app` = **196 tests** ; `main` est testé (10 tests dans
`test_main`).

`test_app` est POSIX-only (`/tmp`, `mkdtemp`, `setenv`, `getcwd`) ; sur Windows, il est ignoré explicitement (exit 77 + `SKIP_RETURN_CODE`) : le target compile toujours `app.c`/UI, mais l'intégration `app_run` n'est pas exécutée. `test_keyconf` et `test_cwd` sont compilés en stubs vides sur Windows ; les autres suites, dont `test_utf8_console` et `test_content_view` (qui utilise `TEMP` sous Windows), sont exécutées. Le décompte 196 est donc valable sur Linux.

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
// "00000000 | 41 42 43 44 45 46 47 48 - 49 4A 4B 4C 4D 4E 4F 50 | ABCDEFGHIJKLMNOP"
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

`tests/test_util.c` — 26 tests couvrant :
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
    off_t  size;         // Taille en octets (st_size, dossier inclus)
    time_t ctime;        // Heure de changement (stat.st_ctime)
    int    is_dir;       // 1 = dossier, 0 = fichier
} Entry;

typedef enum {
    SORT_NAME = 0,   // Par nom (défaut, touche n)
    SORT_EXT,        // Par extension (touche e)
    SORT_SIZE,       // Par taille (touche s)
    SORT_DATE        // Par date de changement (st_ctime, touche d)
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
// Renvoie 0 si succès, -1 si erreur open/alloc (liste vide, pas d'arrêt).
// `dl` doit être vide à l'entrée (ancien contenu libéré) ; en erreur,
// `dl` est vidé.
int dirlist_load(DirList *dl, const char *path);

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
* **Erreurs** : `opendir`/allocation/`realloc` → `-1` (liste vidée, pas d'`exit`) ;
  `stat` échoue → size=0, ctime=now, is_dir=0. Les liens symboliques sont
  suivis : un lien vers un dossier est un dossier, et un lien cassé est un
  fichier de taille 0. Le chargement travaille sur une liste temporaire et ne
  remplace `dl` qu'en cas de succès ; `dl` doit donc être vide à l'entrée.
* **Modes de tri** : nom (défaut), extension, taille, date.
  Les dossiers restent toujours en tête de liste.

### Tests entry

`tests/test_entry.c` — 21 tests : chargement OK, chemin inexistant (-1),
chemin trop long (-1/ENAMETOOLONG), remplacement d’une liste existante,
échec qui libère/vide l’ancienne liste, échec de `realloc` en cours de
liste, échec de `realloc` pour l’entrée `".."`, restauration normale de
`realloc` après échec, tri dossiers premiers, `..` présent/absent, get hors
bornes, free, croissement au-delà de la capacité initiale, tri par défaut
(nom), tri par extension, tri par taille, tri par date, arguments NULL,
liste vide, nom de 255 caractères non tronqué (POSIX), lien cassé (POSIX),
et lien vers dossier suivi (POSIX).

---

## `layout` — Géométrie terminal pure

**Rôle** : Découpe un rectangle `rows × cols` en zones fixes
pour bandeau + pied + 3 vues.

### Type layout

```c
typedef struct {
    int rows;      // Hauteur terminal
    int cols;      // Largeur terminal
    int banner_h;  // = 1 (toujours)
    int footer_h;  // = 1 (toujours)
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
footer_h = 1
usable   = rows - 2 (min 1)

left_w  = cols * 2 / 5        // 40%
left_w  = clamp(left_w, 1, cols)
right_w = cols - left_w       // ≥ 1

rtop_h  = usable / 3          // 1/3
rtop_h  = max(rtop_h, 1)
rbot_h  = usable - rtop_h     // ≥ 1
```

### Tests layout

`tests/test_layout.c` — 4 tests : 80×24 (attentes dérivées du pied de
page), 3×80 (clamp à une ligne utilisable), 0×0 et 1×1 (dimensions
sûres).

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
    KEYACT_MOUSE_TOGGLE,          // m/M
    KEYACT_SORT_NAME,             // n
    KEYACT_SORT_EXT,              // e
    KEYACT_SORT_SIZE,             // s
    KEYACT_SORT_DATE              // d
} KeyAction;
```

### API keymap

```c
// Décode séquences post-ESC : ESC [ A, ESC O B, ESC [ 5 ~,
// ESC [ H/F, ESC h/t
// seq[0..len-1] = octets après ESC ; len==0 → ESC seul
KeyAction keymap_decode(const int *seq, int len);

// Caractère simple : mapping complet fourni par keymap_from_char
// ('\n'/'\r' -> ENTER, 'q'/'Q' -> ESC, 'k'/'K' -> UP, 'j'/'J' -> DOWN,
// 'b'/'B' -> PPAGE, ' '/f/F -> NPAGE, 'g' -> HOME, 'G' -> END,
// 'h'/'H' -> HEX, 't'/'T' -> TEXT, 'm'/'M' -> MOUSE_TOGGLE, '?' -> HELP,
// 'n'/'N' -> SORT_NAME, 'e'/'E' -> SORT_EXT, 's'/'S' -> SORT_SIZE,
// 'd'/'D' -> SORT_DATE, KEYACT_NONE otherwise).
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
| `ESC h` / `ESC H` | `HEX` (Alt+H) |
| `ESC t` / `ESC T` | `TEXT` (Alt+T) |
| `ESC` seul (len=0) | `ESC` |

Les séquences CSI supplémentaires (ex. `[18~`) ne sont pas décodées par
`keymap_decode` : elles peuvent être surchargées via `keyconf`
(`yas.cfg`, section `[keys]`).

### Tests keymap

`tests/test_keymap.c` — 24 tests : toutes flèches (CSI/SS3),
Home/End, Page Up/Down (y compris `f`/`F`), Alt+H/T, ESC seul, caractères
simples, et séquences CSI inconnues (F-keys retirés).

---

## `keyconf` — Mapping de touches configurable

**Rôle** : Lecture du fichier `~/.config/yas/yas.cfg` (section `[keys]`)
pour surcharger les mappings de touches par défaut. Sans ncurses, donc
testable unitairement.

### Types keyconf

```c
typedef struct {
    KeyAction simple[256];   /* par caractere simple ('d', '\n', ...) */
    KeyAction fkey[16];      /* reserve : F-keys non supportees, jamais renseignees */
    KeyAction escape;        /* par ESC seul */
    char csi_seqs[8][16];    /* sequences post-ESC configurees (ex: "[A") */
    KeyAction csi_actions[8];
    int csi_count;
} KeyMap;
```

### API keyconf

```c
// Remplit km avec les valeurs de base : ESC et '\n'/'\r' -> ENTER.
// Les autres mappings par défaut sont appliqués par keymap_from_char()
// dans l'application ; aucun fichier n'est écrit.
void keyconf_defaults(KeyMap *km);

// Charge ~/.config/yas/yas.cfg (section [keys]) et surcharge les defaults
// (clés reconnues : sort_*, toggle_hex/text, quit/escape).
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
sort_name  = n
sort_ext   = e
sort_size  = s
sort_date  = d
toggle_hex = h
toggle_text = t
quit       = ESC
```

Les seules clés reconnues sont `sort_name`, `sort_ext`, `sort_size`,
`sort_date`, `toggle_hex`, `toggle_text`, `quit` et `escape` ; tout le
reste est ignoré. Les valeurs sont `ESC`, une lettre simple, `Alt+X`
(équivaut à la séquence post-ESC `X`) ou une séquence post-ESC (ex. `[A`,
`[18~`). Les F-keys (F1..F15) sont reconnues par le parseur mais non prises
en charge par l'interface : toute affectation F-key est ignorée avec un
avertissement sur stderr, et `keyconf_lookup_fkey` retourne `KEYACT_NONE`.
Les autres valeurs (`ESC`, lettre simple, `Alt+X`, séquence CSI) restent
disponibles.

`keyconf_defaults` ne fait que mettre ESC/newline/CR, zéro F-key et zéro
séquence CSI ; les autres touches par défaut viennent de `keymap_from_char`.
Les F-keys restent à zéro car `keyconf_load` les ignore. Aucun fichier n'est
écrit au démarrage : `keyconf_create_default` existe (et est testé) mais
`app_run` ne l'appelle pas.

### Tests keyconf

`tests/test_keyconf.c` — 13 tests : valeurs de base (ESC, newline/CR,
F-keys vides), surcharge sort_date, surcharge ESC, surcharge quit par lettre
simple, surcharge quit par séquence CSI, F-keys ignorées avec avertissement,
sans HOME, Alt+x, valeur invalide, fichier absent, surcharge séquence CSI,
fichier custom, et création du défaut.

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

// Charge last_dir depuis ~/.config/yas/yas.cfg.
// Retourne 0 si trouvé (dir copié dans buf), -1 si absent/erreur.
int cwd_load_last_dir(char *buf, size_t n);

// Sauvegarde last_dir dans ~/.config/yas/yas.cfg.
// Préserve les autres lignes (ex. [keys]) et crée le répertoire si nécessaire.
// Retourne 0 si OK, -1 si erreur.
int cwd_save_last_dir(const char *dir);

// Charge last_rows/last_cols depuis ~/.config/yas/yas.cfg.
// Retourne 0 si trouvé (valeurs définies), -1 si absent/erreur.
int cwd_load_win_size(int *rows, int *cols);

// Sauvegarde last_rows/last_cols dans ~/.config/yas/yas.cfg.
// Préserve les autres lignes et last_dir. Valide rows>0, cols>0.
// Retourne 0 si OK, -1 si erreur.
int cwd_save_win_size(int rows, int cols);

// Crée ~/.config/yas (et les parents) s'ils n'existent pas.
// Retourne 0 si OK, -1 si erreur.
int cwd_ensure_config_dir(void);
```

### Utilisation dans `app` cwd

```c
char startdir[1024];
cwd_save(startdir, sizeof(startdir));  // Au démarrage

// app_run : cible = argv[1] si non vide, sinon last_dir (cfg), sinon "."
// puis chdir(cible), getcwd(curdir), dirlist_load(&dl, curdir).
// Aucune restauration de taille fenêtre au démarrage : le terminal
// garde sa taille (plus d'emission de CSI 8;...t).

// ... navigation, chdir multiples ...

// À la sortie : cwd_save_last_dir(app.curdir)        // Dernier répertoire
// cwd_save_win_size(app.last_rows, app.last_cols)    // Dernière taille (best-effort)
// cwd_restore(startdir)                              // Retour répertoire lancement
```

`cwd_load_win_size` est implémenté et testé mais n'est pas appelé par
`app_run` : la taille n'est pas restaurée au démarrage, pour éviter de
redimensionner le terminal.

Les chemins contenant `\n` ou `\r` sont échappés (`\\`, `\n`, `\r`) avec le
marqueur `last_dir_escaped=1` ; sans ce marqueur, les séquences sont
littérales pour préserver la compatibilité avec les anciens fichiers. Le
fichier de configuration est ajusté en mode `0600` sous POSIX.

### Tests cwd

`tests/test_cwd.c` — 14 tests : save/restore roundtrip,
buffer trop petit, chemin invalide, config roundtrip, config manquant, save vide,
permissions 0600, roundtrip caractères de contrôle, séquences littérales sans
marqueur, win size roundtrip, win size missing, win size invalide, win size
preserve dir, win size valeurs invalides rejetees.

---

## Lancer les tests

```bash
# Tous les tests (196)
ctest --test-dir build --output-on-failure

# Un module spécifique
./build/test_util
./build/test_entry
./build/test_keymap
./build/test_layout
./build/test_cwd

# Couverture détaillée
cmake -B build-cov -DENABLE_COVERAGE=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build-cov -j
ctest --test-dir build-cov --output-on-failure
gcovr build-cov --root . --print-summary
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
* Les modules **sans ncurses** (`util`, `entry`, `layout`, `keymap`, `keyconf`, `cwd`, `platform`, `main`) sont testés directement.
* Les modules **avec ncurses** (`view`, `banner`, `files_view`, `info_view`, `content_view`, `help_view`, `status`) et les helpers UTF-8 sont testés via le **stub ncurses** (`tests/support/ncurses_stub.*`).
