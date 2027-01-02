/*
 * @file    keyconf.c
 * @brief   Mapping de touches configurables depuis ~/.config/yas/yas.cfg.
 * @project yas - ncurses file browser
 * @date    2026-11-30
 */
#include "keyconf.h"
#include "cwd.h"
#include "platform.h"
#include "util.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static const char *config_dir_name = ".config/yas";
static const char *config_file_name = "yas.cfg";

/* keyconf_config_path: construire le chemin du fichier de config. */
static int keyconf_config_path(char *buf, size_t n) {
    const char *home = util_home_dir();
    if (!home) return -1;
    char tmp[1024];
    int r = yas_path_join(tmp, sizeof(tmp), home, config_dir_name);
    if (r < 0) return -1;
    r = yas_path_join(buf, n, tmp, config_file_name);
    return (r >= 0) ? 0 : -1;
}

/* parse_key_value: interpreter une valeur de configuration.
 * Retourne 1=touche simple (*ch), 2=touche fonction (*fn), 3=ESC seul,
 * 4=séquence post-ESC brute (*csi_buf), 0=inconnu. */
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
static int parse_key_value(const char *val, int *ch, int *fn, char *csi_buf, size_t csi_size) {
    if (strcmp(val, "ESC") == 0 || strcmp(val, "esc") == 0) return 3;
    if (val[0] == 'F' && val[1] >= '1' && val[1] <= '9' && val[2] == '\0') {
        *fn = val[1] - '0';
        return 2;
    }
    if (val[0] == 'F' && val[1] == '1' && val[2] >= '0' && val[2] <= '5' && val[3] == '\0') {
        *fn = 10 + (val[2] - '0');
        return 2;
    }
    if ((val[0] == '[' || val[0] == 'O') && val[1] != '\0') {
        size_t len = strlen(val);
        if (len < csi_size) {
            memcpy(csi_buf, val, len);
            csi_buf[len] = '\0';
            return 4;
        }
        return 0;
    }
    if (strlen(val) == 1) {
        *ch = (unsigned char)val[0];
        return 1;
    }
    /* Alt+X => sequence post-ESC "X" (ESC suivi de la lettre X). */
    if (strlen(val) >= 4 &&
        ((val[0] == 'A' && val[1] == 'l' && val[2] == 't') ||
         (val[0] == 'a' && val[1] == 'l' && val[2] == 't')) &&
        val[3] == '+') {
        size_t len = strlen(val + 4);
        if (len == 1 && len < csi_size) {
            csi_buf[0] = val[4];
            csi_buf[1] = '\0';
            return 4;
        }
    }
    return 0;
}

/* keyconf_defaults: initialiser les mappings de base (ESC, newline/CR) et
 * remettre F-keys/CSI a zero ; les lettres viennent de keymap_from_char.
 * Les F-keys ne sont pas supportees par l'interface : toute affectation
 * est ignoree par keyconf_load avec un avertissement. */
void keyconf_defaults(KeyMap *km) {
    memset(km, 0, sizeof(*km));
    km->escape = KEYACT_ESC;
    km->simple['\n'] = KEYACT_ENTER;
    km->simple['\r'] = KEYACT_ENTER;
    km->csi_count = 0;
}

static int csi_find(const KeyMap *km, const char *seq) {
    for (int i = 0; i < km->csi_count; i++)
        if (strcmp(km->csi_seqs[i], seq) == 0) return i;
    return -1;
}

/* keyconf_set_csi: add or replace the action bound to a post-ESC sequence. */
static void keyconf_set_csi(KeyMap *km, const char *seq, KeyAction act) {
    int idx = csi_find(km, seq);
    if (idx < 0 && km->csi_count < 8) {
        idx = km->csi_count++;
        snprintf(km->csi_seqs[idx], sizeof km->csi_seqs[idx], "%s", seq);
    }
    if (idx >= 0) km->csi_actions[idx] = act;
}

/* keyconf_load: lire ~/.config/yas/yas.cfg (section [keys]) et surcharger
 * les mappings par défaut. Les affectations F-keys sont ignorees avec un
 * avertissement car l'interface ne les route pas. Retourne 0 si succes,
 * -1 sinon. */
int keyconf_load(KeyMap *km) {
    char path[1024];
    if (keyconf_config_path(path, sizeof(path)) != 0) return -1;

    FILE *f = fopen(path, "r");
    if (!f) return -1;

    int in_keys = 0;
    char line[256];
    while (fgets(line, sizeof(line), f)) {
        size_t len = strlen(line);
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r'))
            line[--len] = '\0';

        if (len == 0 || line[0] == '#') continue;

        if (strcmp(line, "[keys]") == 0) {
            in_keys = 1;
            continue;
        }
        if (line[0] == '[') {
            in_keys = 0;
            continue;
        }
        if (!in_keys) continue;

        char *eq = strchr(line, '=');
        if (!eq) continue;
        *eq = '\0';
        char *name = line;
        char *val = eq + 1;

        /* Trim espaces autour du nom et de la valeur */
        while (*name == ' ')
            name++;
        size_t nlen = strlen(name);
        while (nlen > 0 && name[nlen - 1] == ' ')
            name[--nlen] = '\0';
        while (*val == ' ')
            val++;
        size_t vlen = strlen(val);
        while (vlen > 0 && val[vlen - 1] == ' ')
            val[--vlen] = '\0';

        int ch = 0, fn = 0;
        char csi_buf[16] = "";
        int type = parse_key_value(val, &ch, &fn, csi_buf, sizeof(csi_buf));
        if (type == 0) continue;

        /* F-keys are not routed by the UI: ignore them explicitly. */
        if (type == 2) {
            fprintf(stderr, "yas: les F-keys ne sont pas supportees ; ignore '%s=%s'\n", name, val);
            continue;
        }

        KeyAction act = KEYACT_NONE;
        if (strcmp(name, "sort_name") == 0)
            act = KEYACT_SORT_NAME;
        else if (strcmp(name, "sort_ext") == 0)
            act = KEYACT_SORT_EXT;
        else if (strcmp(name, "sort_size") == 0)
            act = KEYACT_SORT_SIZE;
        else if (strcmp(name, "sort_date") == 0)
            act = KEYACT_SORT_DATE;
        else if (strcmp(name, "toggle_hex") == 0)
            act = KEYACT_HEX;
        else if (strcmp(name, "toggle_text") == 0)
            act = KEYACT_TEXT;
        else if (strcmp(name, "quit") == 0 || strcmp(name, "escape") == 0) {
            if (type == 1)
                km->simple[ch] = KEYACT_ESC;
            else if (type == 3)
                km->escape = KEYACT_ESC;
            else if (type == 4)
                keyconf_set_csi(km, csi_buf, KEYACT_ESC);
            continue;
        } else {
            continue; /* touche inconnue, ignoree */
        }

        if (type == 1)
            km->simple[ch] = act;
        else if (type == 3)
            km->escape = act;
        else if (type == 4)
            keyconf_set_csi(km, csi_buf, act);
    }
    fclose(f);
    return 0;
}

/* keyconf_lookup_simple: action configuree pour le caractere `ch`. */
KeyAction keyconf_lookup_simple(const KeyMap *km, int ch) { return km->simple[(unsigned char)ch]; }

/* keyconf_lookup_fkey: action configuree pour F(`n`). */
KeyAction keyconf_lookup_fkey(const KeyMap *km, int n) {
    if (n >= 1 && n <= 15) return km->fkey[n];
    return KEYACT_NONE;
}

/* keyconf_lookup_escape: action configuree pour ESC seul. */
KeyAction keyconf_lookup_escape(const KeyMap *km) { return km->escape; }

/* keyconf_lookup_csi: action configuree pour la sequence post-ESC `seq`. */
KeyAction keyconf_lookup_csi(const KeyMap *km, const char *seq) {
    int idx = csi_find(km, seq);
    if (idx < 0) return KEYACT_NONE;
    return km->csi_actions[idx];
}

/* keyconf_create_default: ecrire un yas.cfg par défaut avec toutes les
 * touches documentées (tri, viewer texte/hex, quit) si le fichier
 * n'existe pas encore. Retourne 0 si succes, -1 sinon. */
int keyconf_create_default(void) {
    char path[1024];
    if (keyconf_config_path(path, sizeof(path)) != 0) return -1;

    /* Ne pas écraser un fichier existant. */
    FILE *f = fopen(path, "r");
    if (f) {
        fclose(f);
        return 0;
    }

    if (cwd_ensure_config_dir() != 0) return -1;

    f = fopen(path, "w");
    if (!f) return -1;

    fprintf(f, "# yas - fichier de configuration des touches\n");
    fprintf(f, "# Section [keys] : redefinir les raccourcis clavier.\n");
    fprintf(f, "# Valeurs supportees : ESC, lettre simple (ex: d),\n");
    fprintf(f, "# ou sequence post-ESC (ex: [A).\n");
    fprintf(f, "\n");
    fprintf(f, "[keys]\n");
    fprintf(f, "sort_name = n\n");
    fprintf(f, "sort_ext  = e\n");
    fprintf(f, "sort_size = s\n");
    fprintf(f, "sort_date = d\n");
    fprintf(f, "quit = ESC\n");
    fprintf(f, "\n");
    fprintf(f, "# Exemple de sequence post-ESC (commenté par défaut) :\n");
    fprintf(f, "# sort_name = [18~\n");

    fclose(f);
    return 0;
}
