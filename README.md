# VR-11 : l'épicerie où un enfant apprend à faire les courses

Nous avons choisi une petite épicerie de quartier comme lieu du projet. L'enfant qui s'y promène reçoit une liste et une somme, prend les articles dans les rayons et passe à la caisse ; la caisse lui dit si son budget tient et lui rend la monnaie. Il a neuf ou dix ans, il apprend à faire les courses et il n'a jamais mis de casque. C'est pourquoi tout se passe dans le simulateur, sans casque, avec deux images côte à côte et un déplacement par petits pas.

La pièce est décrite dans `docs/PIECE.md`, avec son plan et ses photos. Nous avons relevé les cotes sur place, au mètre ruban.

## Ce qu'il faut sur la machine

1. **Le kit R3D 1.1.0** (11 décembre 2026). Il n'est pas dans le dépôt : il pèse 348 Mo et c'est l'UE qui le fournit. Il faut donc le télécharger sur la page des versions du dépôt des kits, puis poser le dossier `R3D` dans `Resources/` :

   https://github.com/Rihen-Universe/Nkentseu-Kits/releases

   Le fichier à prendre est `R3D-1.1.0-windows-x86_64-clang18-libcxx-statique.zip`. Une fois posé, `Resources/R3D/KIT.txt` dit ce que le kit contient et ce qu'il demande.

2. **Le compilateur du kit : llvm-mingw 18** (clang 18 avec libc++, la chaîne de NKCode). C'est celui qui nous a servi. Nous avons essayé les autres, et aucun ne lie les bibliothèques du kit : MSVC, gcc et le clang 21 de MSYS2 finissent sur des symboles `std::__1` introuvables ou définis deux fois.

3. **Jenga.** Le kit a été fabriqué avec Jenga 2.12.1, alors que nous avons la 2.8.2. Cette version ne connaît pas `loadkit()`, donc le fichier de projet appelle `useconfig("Resources/R3D/R3D.jenga")`, la forme que le kit documente pour les Jenga plus anciens. Si vous avez Jenga 2.12 ou plus, remplacez cette ligne par `loadkit("Resources/R3D")`.

## Construire

Il faut se placer à la racine du dépôt, dans un terminal où `clang++` est celui de llvm-mingw 18 :

```
set PATH=D:\llvm-mingw-20240619-ucrt-x86_64\bin;%PATH%
jenga build --config Debug
jenga build --config Release
```

Le fichier de projet est `VR11.jenga`. Deux choses nous ont coûté du temps et valent la peine d'être dites :

- les sources sont nommées par leur chemin complet (`%{prj.location}/src/main.cpp`), parce que Jenga cherche un motif de façon récursive : avec `src/**.cpp`, il ramenait aussi les deux exemples du kit (`Resources/R3D/Exemples/*/src/main.cpp`) et le lien échouait sur plusieurs `nkmain` et plusieurs `WinMain` ;
- le kit copie lui-même les nuanceurs, les tables LTC et le compilateur DXC à côté de l'exécutable après chaque construction. Ce n'est pas notre code, il n'y a rien à ajouter.

L'exécutable se trouve ensuite dans `Build/Bin/Debug-Windows/VR11/VR11.exe` (ou dans `Release-Windows` pour la version Release).

## Lancer

Il faut lancer l'exécutable depuis la racine du dépôt, sinon `assets/articles.txt` n'est pas trouvé :

```
Build\Bin\Release-Windows\VR11\VR11.exe
```

Une fenêtre de 1280 × 720 s'ouvre : l'image de l'œil gauche à gauche, celle de l'œil droit à droite. L'application mesure ses 500 premières images, écrit `cadence.txt`, `oeil-gauche.png` et `oeil-droit.png`, puis se ferme toute seule. Si on appuie sur `ÉCHAP` avant la fin, elle s'arrête plus tôt et le rapport dit que la passe est incomplète.

Les touches sont les suivantes : `W` et `S` avancent et reculent d'un cran de 50 cm, `A` et `D` font un pas de côté, `Q` et `E` tournent d'un cran de 45°, `ESPACE` prend ou pose l'objet le plus proche de la main, à 55 cm au plus. `F5` enregistre l'arrangement et `F9` le recharge. La souris fait tourner la tête et `ÉCHAP` ferme la fenêtre. Ces noms viennent de `NKEvent/NkKeyboardEvent.h` du kit (`NkKey::NK_W`, `NK_SPACE`, `NK_F5`, `NK_F9`, `NK_ESCAPE`).

Un panneau lisible est posé sur le comptoir, face à l'entrée : il dit bonjour à Daniel et rappelle les touches, dont `F5` et `F9`. Un « ding » de caisse est placé au comptoir : il se joue au départ et à chaque prise ou pose, plus fort quand la tête s'approche.

Pour mesurer, l'exécutable accepte `--images N`, `--mono` (un seul œil), `--vsync 0|1`, `--optim` (coupe ombres, post-traitement, effets et animation) et `--prediction` (prédiction de pose active, 17 ms d'avance avec NKXR). Le fichier `cadence.txt` donne alors la cadence complète, le temps de rendu, le temps des yeux seuls et le temps du calcul de la prédiction.

## Ce que nous avons vérifié les 13 et 17 décembre 2026

Sur notre poste de travail (nom `NAAMF`, Intel Core i7-11850H, NVIDIA RTX A3000 Laptop, Windows 11 Professionnel) :

- les deux configurations construisent, `Debug` et `Release`, une sur une à chaque fois ;
- l'application se lance, affiche les deux yeux, écrit les deux captures et se ferme seule ;
- la passe de 500 images donne 18,177 ms par image en `Release` le 13 décembre, 17,343 ms le 17 décembre avec la même méthode, et 18,476 ms en `Debug` (les détails sont dans `MESURES.md`) ;
- le rapport du programme donne 12 murs, 5 meubles, un écart de cotes de 0,00 cm, 5 articles et un écart pupillaire de 63 mm, réglable ;
- sur les captures du 17 décembre, nous voyons la pièce, le comptoir, trois articles jaunes et le cube vert de la main ; les articles sont des cubes du kit posés aux dimensions de `assets/articles.txt`, pas des modèles 3D, donc ils ne se distinguent pas encore les uns des autres à l'écran (voir D2.2).

Cette mesure ne dit pas tout : la synchronisation verticale est active, donc les 18,18 ms suivent le rythme de l'écran et non le coût réel du calcul.

## Jalon 4 — 24 décembre 2026

Sur le même poste `NAAMF`, en Release, 500 images, tête fixe, sans synchronisation verticale : la cadence complète reste à ≈17 ms (attente de la fenêtre). Le travail de rendu seul donne : deux yeux 0,847 ms, un œil 0,482 ms (le deuxième œil coûte 0,365 ms) ; avec `--optim`, deux yeux 0,555 ms (0,292 ms gagnés, 34 %). Le détail des quatre passes est dans `MESURES.md`.

Sur la capture d'écran de la fenêtre du 24 décembre, le panneau du comptoir affiche ses quatre lignes noires dans le bon sens sur chaque œil.

Prédiction de pose (minimum 3), mesurée le même jour sur le même poste, 500 images, tête fixe, sans synchronisation verticale : la passe active (`--prediction`) coûte 0,0072 ms de calcul par image et donne 17,232 ms de cadence contre 17,281 ms pour la passe inactive. La cadence ne change pas ; le détail est dans `MESURES.md`.

## Jalon 5 — 30 décembre 2026

L'arrangement se garde et se recharge dans un fichier texte `arrangement.txt`, à la racine du dossier de lancement (ignoré par Git). Le module est `src/piece/Sauvegarde.h`.

- `F5` enregistre. Si un article est encore tenu en main, l'enregistrement est refusé et le rapport le dit : il faut d'abord le poser avec `ESPACE`.
- `F9` recharge. La main est vidée et les articles reprennent leur place enregistrée, la tête sa position et son lacet.
- Un fichier absent, incomplet, ou qui porte un nom d'article inconnu ne change rien : l'état en cours reste tel quel.

Le format du fichier, une ligne par article puis la tête, séparé par des points-virgules :

```
# Arrangement VR-11 : article;nom;x_m;y_m;z_m puis tete;x_m;z_m;lacet_rad
article;baguette;1.200;0.850;3.100
tete;2.950;2.500;3.141593
```

Les positions sont en mètres dans le repère de la pièce (voir `DECISIONS.md`, D1.2), le lacet en radians. Les noms sont ceux de `assets/articles.txt`. Au rechargement, les positions sont ramenées dans les murs si elles en sortent.

Vérification datée du 30 décembre 2026 sur le poste `NAAMF` : la construction Release passe, l'application se lance et se ferme seule ; l'enregistrement puis le rechargement rendent le même arrangement, et les fichiers absent, incomplet ou avec un nom inconnu sont refusés sans rien changer. Le détail est dans `MESURES.md`.

Les touches ont aussi été essayées dans la fenêtre le 30 décembre 2026, même poste, même build Release : `F5` écrit `arrangement.txt` (5 articles et la tête), `F9` recharge un arrangement préparé (tête remise à 1,20 m ; 3,00 m), et `F5` avec un article en main est refusé (`garde refusee : posez d'abord l'article tenu (ESPACE)`) sans réécrire le fichier.

## Version du kit

R3D **1.1.0** (NKXR + NKRenderer + NKRHI + NKAudio, publié le 11 décembre 2026, fabriqué avec Jenga 2.12.1, clang 18 et libc++).

## Vidéo

À ajouter en semaine 6 (jalon 6), avec le paquet et `docs/ESSAI.md`.
