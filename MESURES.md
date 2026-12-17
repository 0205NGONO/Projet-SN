# Mesures

Chaque chiffre porte sa machine, sa méthode et sa date. Nous n'inventons rien et nous ne recopions pas la valeur d'un autre poste.

| Membre | Machine (processeur, carte, système) | Méthode (nombre d'images) | Date | Temps d'image moyen |
|--------|--------------------------------------|---------------------------|------|---------------------|
| NGONO AMBASSA Agnès Marie France | poste `NAAMF` : Intel Core i7-11850H, Intel UHD Graphics + NVIDIA RTX A3000 Laptop, Windows 11 Professionnel | 500 images, Release, tête fixe, deux yeux 640 × 720, OpenGL 4.6 sur la RTX A3000 | 13/12/2026 et 17/12/2026 | **18,177 ms** le 13/12 ; 17,343 ms le 17/12, même méthode ; 18,476 ms en Debug, pour comparer |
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

## Ce que la mesure du 13/12/2026 dit, et ce qu'elle ne dit pas

- La fenêtre est en synchronisation verticale (`vsync = true` dans `src/main.cpp`). Les 18,18 ms suivent donc le rythme de l'écran, pas le coût du calcul. Nous gardons cette valeur comme référence pour le jalon 4, sans en tirer de conclusion sur les 90 images par seconde.
- Pour comparer nos deux machines, il faut garder la même configuration (Release), la même taille d'yeux (640 × 720) et la tête fixe.
- Au jalon 3, nous ajouterons ici la mesure de la prédiction de pose, active puis inactive.
