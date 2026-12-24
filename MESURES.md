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

## Ce que la mesure du 13/12/2026 dit, et ce qu'elle ne dit pas

- La fenêtre est en synchronisation verticale (`vsync = true` dans `src/main.cpp`). Les 18,18 ms suivent donc le rythme de l'écran, pas le coût du calcul. Nous gardons cette valeur comme référence pour le jalon 4, sans en tirer de conclusion sur les 90 images par seconde.
- Pour comparer nos deux machines, il faut garder la même configuration (Release), la même taille d'yeux (640 × 720) et la tête fixe.
- Au jalon 3, nous ajouterons ici la mesure de la prédiction de pose, active puis inactive. Elle n'est pas encore faite.
