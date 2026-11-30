# Le jeu de la vie de Conway : explication du projet (groupe 1)

Ce document explique **tout le projet**, simplement, pour que n'importe qui (du groupe ou pas) puisse le comprendre et répondre aux questions du jury.

---

## 1. Le jeu de la vie, en 30 secondes

Le jeu de la vie a été inventé en 1970 par le mathématicien britannique **John Horton Conway** (d'où le nom « Conway » partout dans le projet).

On a une grille de cases. Chaque case est **vivante** ou **morte**. À chaque tour (une **génération**), on regarde les 8 voisines de chaque case :

| Case actuelle | Voisines vivantes | Case au tour suivant |
|---|---|---|
| morte | exactement 3 | **naît** (devient vivante) |
| vivante | 2 ou 3 | **survit** |
| vivante | autre nombre | **meurt** (solitude ou surpopulation) |

On appelle cette règle **B3/S23** (« Born 3, Survive 2 ou 3 »).

Nos bonus :
- **les pierres** (obstacles) : une case « pierre » ne change jamais et ne compte pas comme vivante ;
- **la grille torique** : les bords se rejoignent (sortir à droite fait revenir à gauche, comme dans Pac-Man).

---

## 2. Compiler et lancer

Tout le code est dans `groupe1/code/`.

| Quoi | Commande |
|---|---|
| Mode console | `./build.sh` puis `./life exemples/planeur.txt 20` |
| Tests | `g++ -std=c++17 -Wall -Wextra -o tests tests.cpp` puis `./tests` |
| Interface (Linux) | `gui/build_gui.sh` puis `./gameboy` |
| Interface (Windows) | `gui\build_gui.bat` puis `gameboy.exe` |

L'interface utilise **SFML 2.6** (bibliothèque graphique). Sous Windows, `build_gui.bat` attend SFML dans `C:\SFML-2.6.2` et le compilateur dans `C:\mingw64`.

**Pourquoi des `.cpp` qui s'incluent entre eux ?** On compile un seul fichier (`main.cpp`) qui inclut les autres. Chaque fichier a une protection `#ifndef ... #define ... #endif` pour ne pas être inclus deux fois. C'est plus simple à compiler qu'un projet avec des `.h` séparés.

---

## 3. Le format des fichiers de grille

Exemple, `exemples/clignotant.txt` :

```
5 5
0 0 0 0 0
0 0 1 0 0
0 0 1 0 0
0 0 1 0 0
0 0 0 0 0
```

- Première ligne : nombre de **lignes**, puis nombre de **colonnes**.
- Ensuite : `0` = morte, `1` = vivante, `2` = pierre.

Les exemples fournis : `planeur.txt`, `clignotant.txt`, `pulsar.txt`, `pierres.txt`.

---

## 4. La logique du jeu (les classes « métier »)

Ces fichiers ne savent **rien** de l'affichage. Le mode console et l'interface graphique les utilisent tous les deux.

```
CellState (abstraite)          Rules (abstraite)
 ├── AliveState                  └── ConwayRules (B3/S23)
 ├── DeadState
 └── StoneState

Cell        : une case, son état, la liste de ses voisines
Organism    : la grille de Cell + l'historique de toutes les générations
Game        : déroule une partie (avancer, détecter la fin)
```

### `cellstate.cpp` : l'état d'une cellule (polymorphisme)

`CellState` est une **classe abstraite** : elle déclare `isAlive()` et `symbol()` sans les définir (`= 0`). Trois classes filles les définissent :

- `AliveState` : vivante, s'affiche 🟩
- `DeadState` : morte, s'affiche 🟥
- `StoneState` : pierre, `isStone()` renvoie `true`, s'affiche ⬛

Il n'existe qu'**un seul objet** de chaque état (`ALIVE_STATE`, `DEAD_STATE`, `STONE_STATE`) : les cellules pointent vers eux. Ça évite de créer des milliers d'objets identiques.

### `rules.cpp` : la règle du jeu (deuxième hiérarchie)

`Rules` est abstraite avec une seule méthode : `next(état actuel, nombre de voisines vivantes)` qui renvoie l'état suivant.
`ConwayRules` l'implémente :
- une pierre reste une pierre ;
- sinon on applique B3/S23.

**Intérêt :** pour une autre règle (par exemple HighLife), on crée une nouvelle classe fille de `Rules`, **sans modifier** `Cell` ni `Organism`.

### `cell.cpp` : une case

Une `Cell` connaît :
- son état actuel (`state`) et son prochain état (`nextState`) ;
- la liste de ses voisines (`neighbors`).

Deux méthodes importantes :
- `computeNext(rules)` : compte les voisines vivantes et demande à la règle le prochain état ;
- `applyNext()` : remplace l'état actuel par le prochain.

### `organism.cpp` : la grille

- `grid` : toutes les cellules.
- Au moment de la création, `linkNeighbors` donne à chaque cellule ses 8 voisines (en mode torique, les coordonnées « font le tour »).
- `history` : une copie (vivante oui/non) de **chaque génération**. Elle sert au replay et à détecter les cycles.

**Le calcul d'une génération (`nextstep`) se fait en deux passes :**
1. toutes les cellules **calculent** leur prochain état (`computeNext`) ;
2. puis toutes les cellules **l'appliquent** (`applyNext`).

Pourquoi deux passes ? Si une cellule changeait tout de suite, ses voisines calculées après elle verraient déjà le nouvel état, et le résultat serait faux.

Autres méthodes : `init_from_file` (lire un fichier), `saveToFile` (écrire au même format), `alreadySeen` (cette grille a-t-elle déjà existé ?).

### `game.cpp` : une partie

`Game` contient la règle et l'organisme, et décide **quand la partie s'arrête** :
- **figée** : la grille ne bouge plus (période 1) ;
- **cycle** : la grille revient à un état déjà vu (période 2 ou plus, par exemple le clignotant) ;
- **limite** : nombre maximum de générations atteint (200 par défaut dans l'interface).

Pour un oscillateur (comme le pulsar), le joueur peut appuyer sur START pour continuer quand même (`keepGoing`).

---

## 5. Le mode console (`main.cpp`)

```
./life                      grille aléatoire 50x50, résultats dans aleatoire_out/
./life planeur.txt          grille du fichier, résultats dans planeur_out/
./life planeur.txt 20       pareil, 20 générations au maximum (100 par défaut)
```

À chaque génération, la grille est **affichée** dans le terminal et **écrite** dans `<nom>_out/gen_<n>.txt`, au même format que le fichier d'entrée. Le programme s'arrête dès qu'une grille a déjà été vue (stable ou en boucle).

---

## 6. Les tests (`tests.cpp`)

18 vérifications, chacune affiche `[OK]` ou `[ECHEC]`.

La fonction principale est **`gridAfter`** : on lui donne une grille de départ, un nombre de générations et la grille attendue. Elle fait tourner le jeu, puis compare. C'est comme un **corrigé** : on sait à l'avance ce que le jeu doit donner, et on vérifie qu'il le donne bien. `gridAfterFile` fait pareil avec des fichiers.

Ce qui est testé :
- les **règles** (naissance, survie, mort par solitude ou surpopulation) ;
- le **bloc** (ne bouge jamais) ;
- le **clignotant** (alterne tous les 2 tours, et `Game` trouve bien une période 2) ;
- le **planeur** (se déplace en diagonale) ;
- le mode **torique** ;
- les **pierres** (ne changent jamais) ;
- les **fichiers** (fichier absent, sauvegarde puis relecture, exemple du clignotant).

---

## 7. L'interface graphique (`gui/`)

On joue au jeu de la vie **dans une console de jeu dessinée**. Au lancement, on choisit sa console ; on peut en changer à tout moment avec **TAB**.

| Console | Écran | Particularité |
|---|---|---|
| **Conway Boy** | 160 x 144, 4 verts | la console portable classique |
| **Conway DS** | 2 écrans de 256 x 192, bleus | l'écran du bas est **tactile** : la souris sert de stylet |
| **Conway Switch** | 320 x 180 (16:9), en couleur | Joy-Con bleue et rouge, **vraie manette** possible (Joy-Con en Bluetooth) |

Tout est dessiné **par le code** avec des formes SFML (rectangles, cercles, dégradés) : aucune image n'est chargée. Les noms et logos sont les nôtres (« Conway »), pas ceux de Nintendo.

### Les trois idées principales

**1. La `Console` (classe abstraite) : la coque.**
Elle dessine le boîtier, les boutons et place l'écran. `GameBoy`, `DS` et `Switch` sont trois **classes filles**. Chacune redéfinit `getResolution()`, `getPalette()`, `draw()`, `buttonAt()`...
→ C'est du **polymorphisme** : l'application manipule « une console », sans savoir laquelle.

**2. La `Scene` (classe abstraite) : ce qu'affiche l'écran.**
Une scène par écran du jeu :

| Scène | Rôle |
|---|---|
| `BootScene` | allumage : le logo descend |
| `MenuScene` | menu principal (avec un vrai jeu de la vie qui tourne en fond) |
| `SettingsScene` | réglages : taille, torique, pierres, % de vivantes, limite, vitesse |
| `EditorScene` | dessiner sa grille, poser des motifs (planeur, pulsar, canon de Gosper...), annuler avec B |
| `FilesScene` | choisir un fichier du dossier `exemples` |
| `SimulationScene` | la simulation, avec pause, vitesse, génération par génération |
| `ReplayScene` | revoir n'importe quelle génération (pas de 1, 10, 50 ou 100) |

Une scène reçoit des **boutons logiques** (`Button::A`, `Button::Up`...) et dessine dans un **écran de W x H pixels**. Elle ne sait pas sur quelle console elle tourne, ni si le bouton vient du clavier, de la souris ou d'une manette. Tout est placé par rapport à W et H, donc la même scène marche sur les trois consoles.

**3. L'`App` : le chef d'orchestre.**
Elle crée la fenêtre et fait tourner la **boucle principale** 60 fois par seconde :
1. lire les événements (clavier, souris, manette) et les traduire en boutons ;
2. mettre à jour la scène (`update`) ;
3. dessiner la scène dans l'écran, puis la console autour.

Quand une scène veut changer d'écran, elle **renvoie** l'identifiant de la scène suivante (`SceneId::Menu`...), et c'est l'App qui la crée (fonction `makeScene`, une « fabrique »). De même, `makeConsole` crée la bonne console.

### Les autres fichiers de l'interface

| Fichier | Rôle |
|---|---|
| `screen.cpp` | l'écran : une petite image (ex. 160 x 144) avec 4 couleurs, agrandie à l'affichage |
| `pixelfont.cpp` | une police de caractères « pixel » écrite à la main (chaque lettre = 5 x 7 points) |
| `gridview.cpp` | calcule la taille des cases pour que la grille tienne dans l'écran, centrée |
| `patterns.cpp` | les motifs prédéfinis de l'éditeur |
| `settings.cpp` | tous les réglages du joueur |
| `buttons.cpp` | la liste des boutons logiques |
| `touchpad.cpp` | les boutons dessinés sur l'écran tactile de la DS |
| `console_picker.cpp` | l'écran de choix de la console au lancement |

### Les commandes

| Touche | Bouton |
|---|---|
| Flèches | croix directionnelle |
| X ou Espace | A |
| C ou Retour arrière | B |
| V / B | X / Y (DS et Switch) |
| Entrée | START (+ sur la Switch) |
| Shift | SELECT (− sur la Switch) |
| TAB | changer de console |
| F11 | plein écran / fenêtre |
| Échap | quitter |

On peut aussi **cliquer** sur les boutons dessinés, **cliquer sur la grille** dans l'éditeur, et brancher une **manette** : chaque appui affiche « Manette : bouton N » dans le terminal, ce qui permet d'ajuster le tableau `joystickToButton` dans `app.cpp`.

On peut aussi donner un fichier au lancement : `./gameboy exemples/planeur.txt`. La simulation démarre alors directement.

---

## 8. Les notions de POO utilisées (à citer au jury)

| Notion | Où dans le projet |
|---|---|
| **Classe abstraite** | `CellState`, `Rules`, `Console`, `Scene` (méthodes `= 0`) |
| **Héritage** | `AliveState`/`DeadState`/`StoneState`, `ConwayRules`, `GameBoy`/`DS`/`Switch`, les 7 scènes |
| **Polymorphisme** | la cellule appelle `rules.next(...)` sans savoir quelle règle ; l'App appelle `console->draw(...)` et `scene->draw(...)` sans savoir lesquelles |
| **Encapsulation** | attributs `private` (ex. la grille d'`Organism`), accès par des méthodes (`getStep`, `isAliveAt`...) |
| **Ouvert/fermé (SOLID)** | ajouter une console, une scène ou une règle = ajouter une classe, sans modifier les autres |
| **Séparation logique / affichage** | `organism.cpp`, `game.cpp`... ne contiennent aucun code d'affichage graphique |
| **Gestion de la mémoire** | `Organism` crée ses cellules avec `new` et les supprime dans son destructeur ; la copie est interdite (`= delete`) pour ne pas supprimer deux fois |
| **Pointeurs intelligents** | `std::unique_ptr` pour la console et la scène actuelles (supprimées automatiquement) |

### Les patrons de conception (design patterns) qu'on retrouve

| Patron | Où | En une phrase |
|---|---|---|
| **Stratégie** | `Rules` / `ConwayRules` | la règle est un objet interchangeable, donné à `Organism` |
| **État** | `CellState` et ses filles | le comportement d'une cellule dépend de l'objet état vers lequel elle pointe |
| **Poids-mouche** | `ALIVE_STATE`, `DEAD_STATE`, `STONE_STATE` | un seul objet par état, partagé par toutes les cellules |
| **Fabrique** | `makeScene`, `makeConsole` | une seule fonction sait créer le bon objet à partir d'un identifiant |

Les diagrammes UML (classes, activité, séquence) sont dans le livrable du groupe.

---

## 9. Questions probables du jury

**Pourquoi deux hiérarchies (états et règles) ?**
Parce que ce sont deux choses différentes : *ce qu'est* une cellule (vivante, morte, pierre) et *comment elle évolue* (la règle). On peut changer l'un sans toucher à l'autre.

**Comment détectez-vous la fin ?**
On garde chaque génération dans `history`. Si la nouvelle grille est identique à une ancienne, le jeu est soit figé, soit en boucle. La distance entre les deux donne la période.

**Pourquoi calculer en deux passes ?**
Pour que toutes les cellules utilisent l'état de la même génération (voir section 4).

**Comment marche le mode torique ?**
Quand on cherche une voisine hors de la grille, on « replie » la coordonnée avec un modulo : la ligne −1 devient la dernière ligne.

**Comment ajouter une nouvelle console ?**
Créer une classe fille de `Console` (comme `ds.cpp`), puis ajouter une ligne dans `makeConsole` (`console_picker.cpp`). Rien d'autre ne change.

**Comment la DS sait-elle qu'on touche l'écran du bas ?**
Au clic, l'App regarde si la souris est sur un bouton, sur l'écran du haut ou sur l'écran du bas. Elle convertit la position en pixel de cet écran, puis la donne à la scène (`onSecondScreenClick`).

**Comment testez-vous que le jeu est juste ?**
Avec `gridAfter` : on part d'une grille connue, on avance de N générations, et on compare avec le résultat attendu (section 6).

**D'où vient le nom « Conway » ?**
De John Horton Conway, l'inventeur du jeu de la vie (1970).

---

## 10. Les limites connues (à assumer si on nous les pose)

- **Des `.cpp` inclus au lieu de `.h` + `.cpp`** : plus simple à compiler, mais tout est recompilé à chaque fois. Sur un gros projet, on séparerait déclarations (`.h`) et définitions (`.cpp`).
- **L'historique garde toutes les générations en mémoire** : parfait pour le replay et la détection de cycles, mais sur une très grande grille et des milliers de générations, ça prendrait beaucoup de mémoire. C'est pour ça qu'il y a une limite (200 générations par défaut dans l'interface).
- **Les cellules sont créées avec `new` et supprimées à la main** dans le destructeur d'`Organism`. Ça marche (et la copie est interdite pour éviter les doubles suppressions), mais des `std::unique_ptr` seraient plus sûrs.
- **La correspondance des boutons de la Joy-Con** dépend de Windows : elle est à ajuster avec la vraie manette (les numéros s'affichent dans le terminal).
- **Pas de parallélisation** (bonus non fait) : le calcul d'une génération se fait sur un seul cœur du processeur.
