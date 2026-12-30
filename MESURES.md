# Mesures

Chaque chiffre porte sa machine, sa méthode et sa date. Nous n'inventons rien et nous ne recopions pas la valeur d'un autre poste.

| Membre | Machine (processeur, carte, système) | Méthode (nombre d'images) | Date | Temps d'image moyen |
|--------|--------------------------------------|---------------------------|------|---------------------|
| NGONO AMBASSA Agnès Marie France | poste `NAAMF` : Intel Core i7-11850H, Intel UHD Graphics + NVIDIA RTX A3000 Laptop, Windows 11 Professionnel | 500 images, Release, tête fixe, deux yeux 640 × 720, OpenGL 4.6 sur la RTX A3000 | 13/12/2026 et 17/12/2026 | **18,177 ms** le 13/12 ; 17,343 ms le 17/12, même méthode ; 18,476 ms en Debug, pour comparer. Détail par œil au 24/12 ci-dessous. |
| NKENGUE BIDZANGA Ines Bertille | À renseigner par Ines | 500 images, Release, tête fixe, deux yeux 640 × 720 | À renseigner | À mesurer |

Les onze photos et le relevé au mètre ruban sont d'Ines Bertille, le 12 décembre 2026. Chacune de nous fait sa propre mesure de cadence sur sa propre machine : une valeur empruntée à l'autre poste ne veut rien dire.

## Comment nous mesurons

L'application mesure ses images elle-même, sans chronomètre extérieur ; le code est dans `src/piece/Cadence.h`. Au bout de 500 images, elle écrit `cadence.txt` à côté de l'exécutable, avec le nombre d'images et la moyenne en millisecondes, puis elle se ferme.

```
set MESURE_MACHINE=Intel Core i7-11850H, Windows 11
Build\Bin\Release-Windows\VR11\VR11.exe
type cadence.txt
```

Si `MESURE_MACHINE` n'est pas posée, le rapport prend le nom du poste (`COMPUTERNAME`). Il suffit ensuite de recopier `moyenne_ms` dans le tableau, avec la date du jour. Une valeur sans machine, sans méthode et sans date ne compte pas.

## Jalon 4 — coût de la stéréo et optimisation (24/12/2026, poste `NAAMF`)

Même machine et même build Release que le 17/12. La fenêtre est sans synchronisation verticale (`--vsync 0`), au cas où. Cinq cents images par passe, tête fixe, yeux 640 × 720.

La cadence complète reste à ≈17 ms dans tous les modes : une attente dans la boucle de la fenêtre fixe ce pas, même sans synchronisation verticale. Nous mesurons donc aussi le travail de rendu : le temps entre `BeginFrame()` et `Present()`, et à l'intérieur le temps des rendus d'œil seuls (`RenderOeil`).

| Passe | Cadence complète | Temps de rendu | Yeux seuls |
|-------|------------------|----------------|------------|
| `stereo` (deux yeux) | 17,199 ms | 16,756 ms | **0,847 ms** |
| `mono` (un œil) | 17,007 ms | 16,489 ms | **0,482 ms** |
| `stereo --optim` | 17,004 ms | 16,607 ms | **0,555 ms** |
| `mono --optim` | 16,975 ms | 16,601 ms | 0,399 ms |

- **Coût de la stéréo** : 0,847 − 0,482 = **0,365 ms** pour le deuxième œil, soit un facteur 1,76 entre un et deux yeux. Les deux yeux coûtent 0,847 ms sur une image de 17,2 ms.
- **Optimisation** : `--optim` coupe quatre sous-systèmes inutiles à la scène (ombres, post-traitement, effets, animation). Deux yeux : 0,847 → **0,555 ms**, soit **0,292 ms gagnés (34 %)** ; un œil : 0,482 → 0,399 ms (17 %). La cadence complète ne bouge pas, car l'attente de la fenêtre masque ce gain ; le rendu réel descend de 16,756 à 16,607 ms.
- Ce que ces chiffres ne disent pas : la cadence complète reste fixée par la boucle de la fenêtre (≈17 ms). Pour voir le gain des yeux dans la cadence, il faudrait mesurer avec l'attente retirée, ce que le kit ne permet pas à ce jour.

## Prédiction de pose, active puis inactive (minimum 3) — 24/12/2026, poste `NAAMF`

Même machine et même build Release que le jalon 4 (poste `NAAMF` : Intel Core i7-11850H, Intel UHD Graphics + NVIDIA RTX A3000 Laptop, Windows 11 Professionnel). Cinq cents images par passe, tête fixe, deux yeux 640 × 720, sans synchronisation verticale (`--vsync 0`), au cas où. La passe active est lancée en premier avec `--prediction`, la passe inactive ensuite sans cette option.

**Méthode.** La prédiction utilise l'outil du kit NKXR (`NKXR/NkXrPose.h`), dans `src/piece/Prediction.h` : la vitesse angulaire et la vitesse linéaire sont calculées entre les deux dernières poses de la tête, puis la pose est extrapolée de 17 ms (une image à 60 Hz) avec `NkXrTimedPose::PredictAt`. Quand `--prediction` est donné, les deux yeux sont rendus avec la pose prédite ; sans l'option, avec la pose mesurée. Un chronomètre mesure le seul appel de prédiction, image par image. Au démarrage, la passe active vérifie l'outil : une rotation de 1 rad/s sur 17 ms avance le lacet de 0,017 rad (`1.017 rad (attendu 1.017)` au rapport).

| Passe | Cadence complète | Temps de rendu | Yeux seuls | Calcul de la prédiction |
|-------|------------------|----------------|------------|-------------------------|
| active (`--prediction`) | 17,232 ms | 16,590 ms | 0,786 ms | **0,0072 ms** (7,2 µs) |
| inactive | 17,281 ms | 16,669 ms | 0,866 ms | 0 ms |

- **Ce que la prédiction coûte** : 0,0072 ms par image (7,2 µs), mesuré autour du seul appel. C'est moins de 0,05 % d'une image.
- **Ce qu'elle change à la cadence** : rien de visible. La passe active donne 17,232 ms contre 17,281 ms pour l'inactive, soit 0,049 ms d'écart, dans le bruit des passes (la passe inactive de ce jour est à 0,08 ms de la passe `stereo` du jalon 4). La cadence complète reste fixée par l'attente de la fenêtre (≈17 ms).
- **Ce que cette mesure ne dit pas** : le protocole garde la tête fixe, donc la vitesse est nulle et la pose prédite est égale à la pose mesurée. La passe mesure le coût du calcul et montre que la cadence ne bouge pas ; l'effet d'avance sur l'image (17 ms) se voit à la souris quand la tête tourne, mais nous ne l'avons pas mesuré en mouvement. Les deux journaux bruts sont gardés dans `logs/` et les valeurs sont dans `cadence.txt`.

## Jalon 5 — vérification de l'enregistrement et du rechargement (30/12/2026, poste `NAAMF`)

Ce n'est pas une mesure de cadence, mais une vérification de fonctionnement, faite le 30/12/2026 sur le poste `NAAMF` (Intel Core i7-11850H, Intel UHD Graphics + NVIDIA RTX A3000 Laptop, Windows 11 Professionnel), avec llvm-mingw 18 et Jenga 2.8.2.

**Construction.** `jenga build --config Release` : 1 fichier source, compilé 1 sur 1, 0 erreur, lien fait, `VR11.exe` écrit en 13,02 s (13,99 s en tout).

**Enregistrer puis recharger.** Un petit programme de vérification, compilé à part et non livré, appelle `EnregistrerArrangement` puis `RechargerArrangement` de `src/piece/Sauvegarde.h` avec le catalogue de `assets/articles.txt` (5 articles) après avoir décalé un article de 50 cm et donné une position et un lacet de tête. Résultat du 30/12/2026 :

```
articles=5 save=1 load=1 same=1 absent_refuse=1 intact=1 incomplet_refuse=1 inconnu_refuse=1
```

- `save=1` : le fichier `arrangement_essai.txt` est écrit, avec l'en-tête en commentaire, cinq lignes `article;` et une ligne `tete;`.
- `same=1` et `load=1` : après rechargement, les cinq positions des articles, la position de la tête et le lacet (0,750 rad) sont les mêmes qu'à l'écriture, au millimètre et au dix-millième de radian près.
- `absent_refuse=1` et `intact=1` : un fichier absent est refusé et l'état en cours n'est pas modifié.
- `incomplet_refuse=1` : un fichier avec un seul article et sans ligne `tete;` est refusé.
- `inconnu_refuse=1` : un fichier qui porte un nom d'article inconnu est refusé.

Code de sortie du programme de vérification : 0.

**Lancement de l'application.** `VR11.exe --images 20 --vsync 0` sur le même poste : code de sortie 0, rapport complet (5 articles, écart pupillaire 63 mm, moteur audio prêt, `cadence.txt` écrit : 20 images, moyenne 28,556 ms). Vingt images ne suffisent pas pour une mesure de cadence (les premières images portent le démarrage), donc ce chiffre n'est pas reporté dans le tableau du haut. Une passe de 500 images sur le build du 30/12 n'a pas été faite.

**Essai des touches dans la fenêtre et capture du panneau (30/12/2026, même poste).** L'application est lancée depuis la racine (`VR11.exe --images 50000 --vsync 0`), puis arrêtée avec `ÉCHAP`. Les touches sont appuyées dans la fenêtre.

- **Capture du panneau.** Sur la capture de la fenêtre du 30/12, le panneau montre ses cinq lignes noires dans le bon sens sur les deux yeux. La 5e ligne, « F5 : garder   F9 : recharger », est lisible. La capture est gardée dans `logs/jalon5-capture-panneau-5-lignes.png` (dossier ignoré par Git).
- **`F5`.** Le rapport affiche `arrangement enregistre : arrangement.txt (5 articles, tete 2.95 0.80 ...)` et le fichier `arrangement.txt` est écrit à la racine, avec cinq lignes `article;` et une ligne `tete;`.
- **`F9`.** Un `arrangement.txt` préparé avant le lancement avec `tete;1.200;3.000;0.500000` est relu : le rapport affiche `arrangement recharge : arrangement.txt (5 articles)`, puis un `F5` réécrit `tete 1.20 3.00`. La position de la tête est donc bien revenue à celle du fichier. Le journal complet de cet essai est dans `logs/jalon5-fenetre-5.txt`.
- **Ce que cet essai ne dit pas.** Le lacet de la tête a changé pendant l'essai (la fenêtre capte la souris), donc le lacet relu n'a pas été comparé à l'identique ; seuls la position x, z et les articles l'ont été.

**`F5` avec un article en main dans la fenêtre (30/12/2026, même poste).** Même build Release, lancé depuis la racine (`VR11.exe --images 50000 --vsync 0`) et arrêté avec `ÉCHAP`. La fenêtre capte la souris et reçoit le clavier réel : pendant les essais, des appuis involontaires (`F5`, `W`, `S`, `Q`, `E`, `ESPACE`) et des mouvements de souris arrivent dans la fenêtre et faussent un essai en fenêtre active. Pour cette passe, la fenêtre est donc réduite pendant l'envoi des touches, puis restaurée pour la capture.

- **Préparation.** Un `arrangement.txt` est écrit à la racine pendant que l'application tourne : les cinq articles sont placés au même point que la tête (`2.950;1.470;0.800`), donc toujours à 40 cm de la main quelle que soit l'orientation, et la tête est à `2.950;0.800;3.141593`. Une copie est gardée dans `logs/arrangement-refus-prepare.txt`. Le fichier est resté identique pendant 3 s avant l'envoi des touches.
- **`F9` puis `ESPACE`.** Le rapport affiche `arrangement recharge : arrangement.txt (5 articles)`, puis `prise : savon`. Un article est donc bien en main.
- **`F5`.** Le rapport affiche quatre fois `garde refusee : posez d'abord l'article tenu (ESPACE)`. Aucune ligne `arrangement enregistre` n'apparaît après la prise, et le fichier `arrangement.txt` reste identique octet pour octet à la copie de préparation : il n'est pas réécrit.
- **Journal.** `logs/jalon5-fenetre-refus-4.txt` (dossier ignoré par Git). Les essais précédents du même jour (`logs/jalon5-fenetre-refus-1..3.txt`) ne sont pas retenus : des appuis involontaires y ont réécrit `arrangement.txt` avant ou après la prise.
- **Limite.** L'article tenu n'a pas été posé après le refus ; un `F5` main vide avait déjà été vérifié le même jour (§ ci-dessus).

## Ce que la mesure du 13/12/2026 dit, et ce qu'elle ne dit pas

- La fenêtre est en synchronisation verticale (`vsync = true` dans `src/main.cpp`). Les 18,18 ms suivent donc le rythme de l'écran, pas le coût du calcul. Nous gardons cette valeur comme référence pour le jalon 4, sans en tirer de conclusion sur les 90 images par seconde.
- Pour comparer nos deux machines, il faut garder la même configuration (Release), la même taille d'yeux (640 × 720) et la tête fixe.
- La prédiction de pose, active puis inactive, est mesurée le 24/12/2026 ; voir la section « Prédiction de pose, active puis inactive » ci-dessus.
