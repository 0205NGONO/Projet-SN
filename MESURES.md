# Mesures

Chaque chiffre dit sa machine, sa méthode et sa date.

| Membre | Machine (processeur, carte, système) | Méthode (nombre d'images) | Date | Temps d'image moyen |
|--------|--------------------------------------|---------------------------|------|---------------------|
| NGONO AMBASSA Agnès Marie France | Intel Core i7-11850H, Intel UHD Graphics + NVIDIA RTX A3000 Laptop, Windows 11 Professionnel | 500 images, Release, tête fixe, deux yeux 640 × 720 | 13/12/2026 | À mesurer (voir ci-dessous) |
| NKENGUE BIDZANGA Ines Bertille | À renseigner par Ines | 500 images, Release, tête fixe, deux yeux 640 × 720 | À renseigner | À mesurer |

Les onze photos et les relevés au mètre ruban ont été réalisés par NKENGUE BIDZANGA Ines Bertille le 12 décembre 2026. Chaque membre reste responsable de sa mesure de cadence sur sa propre machine.

## Comment la mesure se fait

L'application mesure elle-même ses images (`src/piece/Cadence.h`). À la fermeture, après 500 images, elle écrit `cadence.txt` à côté de l'exécutable, avec le nombre d'images et la moyenne en millisecondes.

```
set MESURE_MACHINE=Intel Core i7-11850H, Windows 11
Build\Bin\Debug-Windows\ProjetSN\ProjetSN.exe
type cadence.txt
```

La ligne `moyenne_ms` se recopie dans le tableau, avec la date du jour. Chaque membre fait sa passe sur sa machine et remplit sa ligne. Une valeur sans machine, sans méthode et sans date ne compte pas.
