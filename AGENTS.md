# AGENTS.md — Guide de codage du projet `yas`

`yas` est un navigateur de fichiers en C (pas C++) utilisant **ncurses**.
Ce document décrit les conventions de codage à respecter dans tout le projet.

## 1. Structure du projet

La structure et l'organisation des fichiers sont décrites dans la
documentation du projet.

## 2. Commandes

- Construire : `cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j`
- Nettoyer : `rm -rf build`
- Tests unitaires : `ctest --test-dir build --output-on-failure`
- Couverture (modules sans ncurses) : `cmake -B build -DENABLE_COVERAGE=ON -DCMAKE_BUILD_TYPE=Debug && cmake --build build -j && ctest --test-dir build` (résumé via `gcovr`). Les modules avec ncurses sont testés via le stub ncurses (`tests/support/ncurses_stub.*`).
- Lint Markdown : `markdownlint '**/*.md' AGENTS.md` (doit passer sans erreur).
- Sanitizers (ASan+UBSan) : `cmake -B build-asan -DENABLE_SANITIZE=ON -DCMAKE_BUILD_TYPE=Debug && cmake --build build-asan -j && ctest --test-dir build-asan --output-on-failure`
- Formatage : `clang-format -i $(git ls-files '*.c' '*.h')` (vérification CI : `clang-format --dry-run --Werror`)
- Analyse statique : `clang-tidy` et `cppcheck` avec les mêmes réglages que la CI (voir `.github/workflows/*.yml`)
- Seuils de couverture : ≥80 % lignes, ≥95 % fonctions, ≥50 % branches sur `src/`

## 3. Principes de conception

### 3.1 SRP (Single Responsibility Principle)

- **Chaque module a une seule responsabilité.** Un fichier `.c`/`.h` = un module.
- Un module ne doit pas mélanger plusieurs responsabilités (ex. : ne pas
  mélanger chargement de répertoire et dessin à l'écran).
- Les modules "purs" (sans ncurses) sont testables unitairement :
  `util`, `layout`, `entry`, `keymap`, `cwd`.
- Les modules liés à ncurses (`view`, `*_view`, `help_view`) sont testables
  unitairement via le stub ncurses (`tests/support/ncurses_stub.*`). Le module
  `app` contient l'IHM et l'orchestration.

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
- Les modules sans ncurses sont testés directement ; les modules ncurses et les helpers sont testés via le stub ncurses (`tests/support/ncurses_stub.*`).

### Couverture et limites

- Couverture actuelle (gcovr, `src/`) : modèle 89.7 % lignes / 97.1 % fonctions / 69.3 % branches ; vues via stub 99.0 / 100 / 62.5 ; `app` 71.1 / 94.4 / 41.8. Seuil CI sur tout `src/` : ≥80 % lignes, ≥95 % fonctions, ≥50 % branches (actuel 87.0 / 97.9 / 61.1). L'objectif de 70 % de branches pour `app` n'est pas atteint ; le seuil CI de 50 % est respecté.
- `test_app` est POSIX-only (`/tmp`, `mkdtemp`, `setenv`, `getcwd`) ; sur Windows, il est ignoré (exit 77), donc l'intégration `app_run` n'est pas exécutée sous Windows.
- Certains tests utilisent des API POSIX et sont ignorés/protégés sous Windows ; le wrapper d'échec `realloc` est spécifique à l'éditeur de liens GNU/Linux.
- La couverture est mesurée sous Linux avec gcovr sur `src/` ; le symbole `main` n'est pas couvert, mais `yas_main` l'est (`main.c` 76 % de lignes), et les vues utilisent le stub ncurses. Le gate CI porte sur `src/`, pas sur les tests.

## 5. Style C

- C standard (C99+), **jamais C++**.
- Compilation sans warning : `-Wall -Wextra`.
- Prototypes déclarés dans `include/`, definitions dans `src/`.
- Libération systématique de la mémoire (`*_free`, `free`, `delwin`...).
- Robustesse : gérer les cas limites (terminal de taille 0, `newwin` NULL).

## 6. Documentation

- La documentation vit dans `docs/`, **regroupée par couche** :
  `docs/APP.md` (app, main), `docs/ARCHITECTURE.md` (architecture),
  `docs/MODEL.md` (util, entry, layout, keymap, keyconf, cwd, platform,
  UTF-8 helpers),
  `docs/USAGE.md` (utilisation), `docs/VIEWS.md` (view, *_view). L'index vit
  à la racine dans `README.md`.
- **Toute création ou modification de code doit mettre à jour le document
  de la couche/module concerné** (et l'index si un module est
  ajouté/retiré). Le code et ses docs ne doivent jamais diverger.
- **Tous les documents `*.md` doivent passer `markdownlint`** (voir §2).
  Les fichiers Markdown sont lintés, pas seulement le code.
- Les documents techniques sont nommés `<LAYER>.md` dans `docs/` ;
  `README.md` ne contient que l'index et le démarrage rapide, jamais les
  détails d'architecture, d'API ou d'utilisation.

### Ajouter un module

1. Créer `include/module.h` + `src/module.c` avec cartouche et commentaires
   de fonction.
2. Ajouter `tests/test_module.c` (direct si sans ncurses, via stub sinon)
   avec le patron AAA.
3. Mettre à jour `CMakeLists.txt` (`YAS_SOURCES`,
   `YAS_CORE_SOURCES`/`YAS_UI_SOURCES`, glob des tests).
4. Documenter dans `docs/MODEL.md`, `docs/VIEWS.md` ou `docs/APP.md` selon
   la couche du module.
5. Mettre à jour l'index dans `README.md` si un module ou un document est
   ajouté/retiré.
