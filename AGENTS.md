# AGENTS.md — Guide de codage du projet `yas`

`yas` est un navigateur de fichiers en C (pas C++) utilisant **ncurses**.
Ce document décrit les conventions de codage à respecter dans tout le projet.

## 1. Structure du projet

La structure et l'organisation des fichiers sont décrites dans la
documentation du projet.

## 2. Commandes

- Construire : `make`
- Nettoyer : `make clean`
- Tests unitaires : `make test`
- Couverture (modules sans ncurses) : `make coverage` (rapport HTML lisible
  dans `build/coverage/coverage_report.txt` via `gcovr`, résumé affiché).
- Lint Markdown : `markdownlint '**/*.md' AGENTS.md` (doit passer sans erreur).

## 3. Principes de conception

### 3.1 SRP (Single Responsibility Principle)

- **Chaque module a une seule responsabilité.** Un fichier `.c`/`.h` = un module.
- Un module ne doit pas mélanger plusieurs responsabilités (ex. : ne pas
  mélanger chargement de répertoire et dessin à l'écran).
- Les modules "purs" (sans ncurses) sont testables unitairement :
  `util`, `layout`, `entry`, `keymap`, `cwd`.
- Les modules liés à ncurses (`view`, `*_view`, `app`) ne contiennent que
  l'IHM et l'orchestration.

### 3.2 Cartouche de fichier

- **Chaque fichier de code commence par un cartouche** au format :

  ```c
  /*
   * @file    <nom du fichier>
   * @brief   <description courte>
   * @project yas - ncurses file browser
   * @date    AAAA-MM-JJ
   */
  ```

### 3.3 Commentaire de fonction

- **Chaque fonction (production ET test) commence par un commentaire**
  indiquant son intention, sur une ligne, juste avant la définition :

  ```c
  /* util_human_size: format a byte count into a human readable string. */
  void util_human_size(off_t sz, char *buf, size_t n) { ... }
  ```

- Même règle pour les prototypes dans les en-têtes et pour les tests.

## 4. Tests unitaires

- Framework maison dans `tests/support/test.h` (sans dépendance externe).
- **Chaque test respecte le patron AAA** avec les commentaires explicites
  `/* Given */`, `/* When */`, `/* Then */` :

  ```c
  TEST(test_layout_80x24)
  {
      /* Given a standard 80x24 terminal */
      Layout l;

      /* When computing the layout */
      layout_compute(&l, 24, 80);

      /* Then the three views split the space as expected */
      CHECK_INT(l.left_w, 32);
  }
  ```

- **Un seul scénario par méthode de test** (un `TEST` = un Given/When/Then).
- Un helper `given_*()` peut factoriser la partie Arrange partagée.
- Les tests ne doivent couvrir que des modules sans dépendance ncurses.

## 5. Style C

- C standard (C99+), **jamais C++**.
- Compilation sans warning : `-Wall -Wextra`.
- Prototypes déclarés dans `include/`, definitions dans `src/`.
- Libération systématique de la mémoire (`*_free`, `free`, `delwin`...).
- Robustesse : gérer les cas limites (terminal de taille 0, `newwin` NULL).

## 6. Documentation

- La documentation vit dans `docs/`, **regroupée par couche** :
  `docs/APP.md` (app, main), `docs/ARCHITECTURE.md` (architecture),
  `docs/MODEL.md` (util, entry, layout, keymap, cwd), `docs/USAGE.md`
  (utilisation), `docs/VIEWS.md` (view, *_view). L'index vit à la racine
  dans `README.md`.
- **Toute création ou modification de code doit mettre à jour le document
  de la couche/module concerné** (et l'index si un module est
  ajouté/retiré). Le code et ses docs ne doivent jamais diverger.
- **Tous les documents `*.md` doivent passer `markdownlint`** (voir §2).
  Les fichiers Markdown sont lintés, pas seulement le code.
