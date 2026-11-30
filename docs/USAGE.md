# Utilisation de `yas`

Guide de référence rapide pour l'utilisateur final.

---

## Lancement

```bash
./yas                    # Répertoire courant
./yas /chemin/vers/dir   # Répertoire donné
```

---

## Interface

L'écran est divisé en **4 zones** :

```text
┌─────────────────────────────────────────────────────────────┐
│ BANDEAU : "Files in <répertoire>" + horloge (rafraîchie/s)  │
├──────────────────────┬──────────────────────────────────────┤
│ GAUCHE               │ HAUT-DROITE                          │
│ Liste fichiers       │ Infos : version, nb fichiers/dossiers,│
│ (dossiers en premier)│ mémoire disponible                   │
│                      ├──────────────────────────────────────┤
│                      │ BAS-DROITE                           │
│                      │ Contenu fichier sélectionné          │
│                      │ (texte ou hexadécimal)               │
└──────────────────────┴──────────────────────────────────────┘
```

---

## Commandes clavier

| Touche | Contexte | Action |
| -------- | ---------- | -------- |
| `↑` / `↓` | Liste / Plein écran | Déplacer sélection / Défiler contenu |
| `Page↑` / `Page↓` | Liste / Plein écran | Défilement par page |
| `Home` / `End` | Liste | Première / dernière entrée |
| `F7`/`F8`/`F9`/`F10` | Liste | Trier nom/ext/taille/date |
| `Entrée` | Liste | Ouvrir : dossier → descendre, Fichier → plein écran |
| `Échap` | Plein écran / Liste | Quitter plein écran → Remonter → Quitter (au dossier initial) |
| `Alt+H` / `Alt+T` | Plein écran | Basculer mode hexadécimal ↔ texte |

> **Note** : `q`/`Q` ne quitte plus l'application.
> Utilisez `Échap` jusqu'à la sortie.
> Toutes les touches sont reconfigurables dans
> `~/.config/yas/yas.cfg` (section `[keys]`), lu au lancement.

---

## Commandes souris

| Action | Zone | Effet |
| -------- | ------ | ------- |
| Molette haut/bas | Liste / Plein écran | Défilement |
| Clic gauche | Liste | Sélectionner la ligne |
| Double-clic gauche | Liste | Ouvrir l'entrée (équivaut à `Entrée`) |
| **Clic droit** | Partout | Comportement `Échap` (quitter plein écran / remonter / quitter) |

---

## Redimensionnement

Le terminal est redimensionné automatiquement : les trois vues
se recalculent instantanément.

---

## Fichiers spéciaux

* `..` : Remonter au répertoire parent (absent à la racine `/`)
* `.` : Masqué (courant)
* Dossiers : affichés avec `<dir>` à la place de la taille
* Fichiers binaires : mode hex recommandé (`Alt+H`)

---

## Raccourcis mémo

| Vouloir... | Faire |
| ------------ | ------- |
| Voir le contenu d'un fichier | `Entrée` (plein écran), `Échap` pour revenir |
| Éditer/visualiser en hex | `Entrée` → `Alt+H` / `Alt+T` pour basculer |
| Remonter d'un niveau | `Échap` (ou clic droit) |
| Quitter `yas` | `Échap` répété jusqu'au dossier de départ |
| Scroller vite | `Page↑`/`Page↓` ou molette souris |
