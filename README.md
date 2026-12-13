# VR-11 : l'épicerie où un enfant apprend à faire les courses

L'enfant reçoit une liste et une somme, prend les articles dans les rayons et passe à la caisse ; la caisse dit si le budget tient et rend la monnaie. L'application sert à un enfant de neuf ou dix ans qui apprend à faire les courses dans une épicerie de quartier, sans avoir jamais mis de casque. Elle se lance dans le simulateur, sans casque.

## Construire

Le kit n'est pas recopié dans le dépôt.

1. Télécharger **R3D 1.1.0** (11 décembre 2026) sur la page des versions du dépôt des kits :
   https://github.com/Rihen-Universe/Nkentseu-Kits/releases
   Prendre `R3D-1.1.0-windows-x86_64-clang18-libcxx-statique.zip`.
2. Extraire l'archive à côté du dépôt (dossier `R3D/`).
3. Copier le fichier de projet de l'exemple VR du kit (`R3D/ExempleVR/projet.jenga`) à la racine, et garder la ligne `files(["src/**.cpp"])` avec `src` en dossier d'inclusion.
4. À la racine :

```
jenga build
```

## Lancer

Mode simulateur, sous Windows :

```
Build/Bin/Debug-Windows/ProjetSN/ProjetSN.exe
```

Touches : `W` `S` avancer et reculer, `A` `D` pas de côté, `Q` `E` tourner d'un cran, `ESPACE` prendre ou poser l'objet visé, `ÉCHAP` fermer. Les noms de touches sont à vérifier dans `NKEvent/NkKeyboardEvent.h` du kit.

## Version du kit

NKXR : **R3D 1.1.0** (NKXR + NKRenderer + NKRHI + NKAudio, publié le 11 décembre 2026 ; demande NKCode 1.7.2 ou plus récent).

## Vidéo

À ajouter en semaine 6 (jalon 6).
