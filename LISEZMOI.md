# INF1900 — Projet final — Équipe 0809 — Robot « Claudette »

**Auteurs** : Jana El Farji, Mehdi Tabti, Adlane Makhlouf

Ce fichier donne les indications utiles pour compiler, installer et lire le code du robot.

---

## 1. Écart avec l'énoncé (convenu avec le professeur)

La **transmission infrarouge a été retirée** du projet. Il n'y a donc pas de robot émetteur : le dossier `app/` contient seulement le programme du robot qui fait le parcours, l'équivalent de `app/Recepteur` dans l'énoncé.

Le départ et l'arrivée se choisissent directement avec les deux boutons du robot :

| Étape | Bouton blanc | Bouton Interrupt |
|---|---|---|
| Choix du départ | A | B |
| Choix de l'arrivée | C | D |

Chaque choix est confirmé par la DEL : 4 Hz pendant 2 s, **vert** pour le bouton blanc, **rouge** pour Interrupt. La DEL passe ensuite à l'**ambre** (état prêt), et un appui sur Interrupt lance le parcours après 2 s.

---

## 2. Compiler et installer

```
cd app
make            compile la librairie de ../lib, puis le programme
make install    programme le robot avec avrdude (USBasp)
make debug      recompile avec les messages de débogage par UART (DEBUG_PRINT)
make clean      supprime les fichiers produits
```

- `make` dans `app/` reconstruit automatiquement la librairie de `lib/` : il n'est pas nécessaire de la compiler à part.
- Les fichiers produits (`.o`, `.a`, `.elf`, `.hex`) sont placés dans `build/`, qui n'est pas suivi par Git.
- Microcontrôleur : ATmega324PA à 8 MHz.

---

## 3. Organisation du code

### `lib/` — librairie statique réutilisable
Des classes qui ne savent rien de l'épreuve et pourraient servir à un autre robot.

| Classe | Rôle |
|---|---|
| `LED` | DEL bicolore : vert, rouge, ambre (alternance rapide des deux) |
| `Button` | Bouton-poussoir avec anti-rebond, actif haut ou actif bas |
| `Sound` | Notes sur le piézo (minuterie 1, mode CTC) |
| `Wheel`, `PWM` | Direction et vitesse d'une roue par le pont en H (minuterie 0) |
| `Delay` | Attentes bloquantes à la milliseconde (minuterie 2) |
| `LineSensor` | Lecture du suiveur de ligne Maker Line (5 capteurs) |
| `DistanceSensor` | Lecture du capteur Sharp par le CAN, avec moyenne mobile |
| `can` | Convertisseur analogique-numérique (fourni par le cours) |

`Timer`, `ExternalInterrupt`, `UART`, `Debug` et `memoire_24` ont été développées pendant les TP. Elles font partie de la librairie, mais **le robot ne les utilise pas** (sauf `UART` et `Debug` avec `make debug`).

### `app/` — programme du robot

| Fichier | Rôle |
|---|---|
| `main.cpp` | Crée les objets matériels et lance le parcours |
| `Course` | Le parcours de l'épreuve, étape par étape. Seule `run()` est publique. |
| `Navigator` | Tous les déplacements : suivi de ligne, pivots, alignement, freinage actif, recherche de poteau |
| `Signals` | Les séquences de DEL et de son demandées par l'énoncé |

---

## 4. Branchement

| Composant | Broches |
|---|---|
| DEL bicolore | PA0 (vert), PA1 (rouge) |
| Capteur de distance Sharp GP2Y0A21YK0F | PA2 (CAN) |
| Suiveur de ligne Maker Line | PA3 à PA7 (D1, capteur de gauche, sur PA3) |
| Roue gauche | PB2 (direction), PB3 (PWM, OC0A) |
| Roue droite | PB5 (direction), PB4 (PWM, OC0B) |
| Bouton Interrupt | PD2 (cavalier IntEN, actif haut) |
| Bouton blanc | PD3 (résistance vers +5 V sur le breadboard, actif bas) |
| Piézo | PD5 (OC1A) et PD4 (masse) |

### Minuteries

| Minuterie | Usage |
|---|---|
| Timer 0 | PWM des deux roues (phase correcte, environ 1,96 kHz) |
| Timer 1 | Notes du piézo (CTC, basculement de OC1A) |
| Timer 2 | Attentes de `Delay` |

---

## 5. Déroulement du parcours (`Course::run()`)

1. Choix du départ et de l'arrivée, confirmation par la DEL, état prêt.
2. **Poteau 1** : approche de la position de balayage, recherche du poteau, signal.
3. Vers le milieu, puis **traversée du carré central** vers l'autre côté de la table.
4. Vers le coin, puis **poteau 2**.
5. Vers le milieu, puis **Stationnement** entre les 4 marqueurs jaunes, signal à 8 Hz jusqu'à un appui sur Interrupt.
6. Sortie du stationnement vers le coin opposé au coin d'arrivée, puis **poteau 3**.
7. Nouvelle traversée du carré central, puis **poteau 4**.
8. **Placement au point d'arrivée**, d'équerre sur la ligne, puis signal d'arrivée en boucle (le nombre de clignotements verts est le nombre de poteaux trouvés).

---

## 6. À savoir pour lire le code

### Le mode miroir
Le parcours est écrit **une seule fois, pour un départ en A**. Le départ en B est son image miroir : `Navigator::mirror(true)` échange la gauche et la droite dans les pivots et dans les positions de ligne demandées, mais **jamais dans ce que le capteur lit**. `Course::run()` active, inverse ou annule le miroir aux endroits où le trajet repart dans l'autre sens. Le même code couvre ainsi les quatre combinaisons de départ et d'arrivée.

### Les déplacements (`Navigator`)
- **Suivi de ligne** (`followUntil`) : la position de la ligne est convertie en décalage de −2 à +2. Pour un petit écart, la roue intérieure passe à la moitié de la vitesse ; pour un grand écart, au tiers. Si la ligne est perdue, le robot tourne du côté où il l'a vue en dernier.
- **Démarrage des pivots** : une impulsion de 100 ms à pleine puissance vainc la friction statique.
- **Arrêt** (`stop`) : une courte impulsion dans le sens inverse du mouvement (freinage actif), puis une pause de 500 ms pour que le robot soit immobile avant l'action suivante.
- **Mise d'équerre** (`alignTo`) : le robot roule vers une ligne perpendiculaire et mesure le temps entre le premier contact et le moment où tous les capteurs la voient. Si ce temps est trop long, il recule, pivote d'un petit pas et recommence.
- **Décalage de côté** (`scootOver`) : chaque roue avance puis recule à tour de rôle, ce qui déplace le robot latéralement sans changer son cap.
- **Recherche de poteau** (`scanForPole`) : pendant le pivot, la ligne est lue toutes les 5 ms et la distance toutes les 50 ms, au rythme du capteur Sharp. Une moyenne mobile sur 4 mesures filtre le bruit.
- **Sécurité** : chaque déplacement qui attend un événement a un délai maximal. Si une ligne est manquée, le robot pivote pour la retrouver au lieu de rouler indéfiniment.

### Les signaux (`Signals`)
Pendant la confirmation d'un poteau, l'énoncé demande trois sons **et** un clignotement à 4 Hz **en même temps**. Les 2 s sont découpées en 16 tranches de 125 ms : le son est lancé sans durée (non bloquant) aux tranches 0, 6 et 12 et coupé aux tranches 4 et 10, pendant que la DEL s'allume une tranche sur deux.

### Constantes et valeurs écrites directement
- Les réglages **partagés** sont des constantes nommées : vitesses, durée du freinage, pause entre les actions, délais maximaux (`Navigator.cpp`, `Course.cpp`).
- Les **durées de déplacement** de `Course.cpp` sont écrites directement, chacune avec un commentaire `(à calibrer)`. Elles ont été calibrées une par une sur la table et changent indépendamment les unes des autres : les regrouper sous un même nom aurait lié des réglages qui n'ont rien à voir.

### Conventions
Le code suit le guide de codage C++ du cours : classes en `PascalCase`, méthodes et variables en `camelCase`, constantes en `SCREAMING_SNAKE_CASE`, attributs privés terminés par `_`, booléens préfixés par `is` ou `has`, compteurs préfixés par `n`, et un en-tête dans chaque fichier (auteurs, description, broches).
