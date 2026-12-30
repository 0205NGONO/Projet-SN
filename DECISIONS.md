# Décisions

Nous notons ici une décision par semaine au moins : le problème, deux options, le choix et la raison. Chaque décision est datée et nous ne la réécrivons pas ensuite.

## S1 — 30 novembre au 6 décembre 2026

### D1.1 — Quel kit prendre

- **Problème** : le projet demande NKXR, NKRenderer, NKRHI et NKAudio, et trois façons de les obtenir nous sont proposées.
- **Option A** : charger chaque kit séparément (NKXR seul, puis NKRenderer, puis NKRHI).
- **Option B** : prendre le kit R3D 1.1.0, qui réunit les quatre et vient avec un exemple VR.
- **Choix** : option B, le R3D 1.1.0 du 11 décembre 2026.
- **Raison** : le sujet l'impose pour éviter les mélanges de versions. L'exemple VR nous a montré la boucle complète, fenêtre puis appareil puis rendu puis image, et le mode d'emploi est en français. Il n'y a aussi qu'une seule version à déclarer dans le README.

### D1.2 — Le repère de la pièce

- **Problème** : les mesures sont données sans repère, et nous avons besoin d'un repère unique pour le plan, pour le code et pour les photos.
- **Option A** : placer l'origine au centre du sol, comme dans l'exercice 4 du chapitre 4.
- **Option B** : placer l'origine au coin intérieur gauche de la porte d'entrée, X le long de la façade vers la droite, Z de la façade vers le fond, Y vers le haut.
- **Choix** : option B.
- **Raison** : nos mesures partent de l'entrée (« à 2,26 m de l'entrée », « à 79 cm de l'entrée »), et avec l'origine à l'entrée chaque cote se lit sans addition. C'est la façade qui porte les portes qui nous a décidées : deux portes de 1,56 m, un montant de 0,58 m et un retour de 1,12 m ne tiennent que sur les 5,90 m, pas sur les 3,70 m. Le mètre virtuel et les murs se vérifient ensuite directement en X, Y et Z.

## S4 — 21 au 27 décembre 2026

### D4.1 — Le panneau lisible et le son placé

- **Problème** : au jalon 2, les cinq articles sont des cubes jaunes indiscernables et la scène ne dit pas quoi faire ; le minimum demande aussi un son placé dans la pièce.
- **Option A** : charger un modèle 3D par article et écrire les consignes dans un menu 2D.
- **Option B** : un tableau posé sur le comptoir, face à l'entrée, avec quatre lignes de texte ; le texte est dessiné par le kit pour chaque œil à partir d'un point du panneau. Un « ding » de caisse synthétisé par NKAudio est placé au comptoir et s'entend plus fort quand on s'en approche.
- **Choix** : option B.
- **Raison** : le tableau est dans la pièce, il bouge avec la vue et se lit de chaque œil ; aucun fichier de police ni de son n'est à déposer. Le panneau dit aussi les touches (`ESPACE`, `Q`, `E`, `W`, `S`). Le son est à la position de la caisse (2,95 m ; 1,10 m ; 2,45 m).

### D4.2 — Comment mesurer la stéréo et l'optimisation

- **Problème** : la cadence complète est fixée par l'attente de la fenêtre (≈17 ms) et ne montre ni le coût du deuxième œil ni le gain de l'optimisation.
- **Option A** : conclure que la stéréo ne coûte rien et que l'optimisation ne sert à rien.
- **Option B** : chronométrer le travail de rendu (`BeginFrame` à `Present`) et les rendus d'œil seuls, en quatre passes : `stereo`, `mono`, `stereo --optim`, `mono --optim`.
- **Choix** : option B. L'optimisation coupe quatre sous-systèmes que la scène n'utilise pas : `NK_SS_SHADOW`, `NK_SS_POST_PROCESS`, `NK_SS_VFX`, `NK_SS_ANIMATION`.
- **Raison** : c'est la seule mesure honnête possible sans retirer l'attente de la fenêtre, que le kit garde. Résultat : le deuxième œil coûte 0,365 ms (0,847 contre 0,482 ms) et l'optimisation fait passer les deux yeux de 0,847 à 0,555 ms (voir `MESURES.md`).

### D4.3 — Comment mesurer la prédiction de pose

- **Problème** : le minimum 3 demande la prédiction de pose active puis inactive, comparées, alors que l'application tourne sans casque et sans runtime XR.
- **Option A** : simuler une prédiction à la main (ajout d'une vitesse au lacet) et comparer deux chiffres sans outil du kit.
- **Option B** : utiliser l'outil NKXR du kit (`NkXrTimedPose::PredictAt`, vitesses angulaire et linéaire entre deux poses), avec une avance de 17 ms (une image à 60 Hz), activé par `--prediction`, et mesure du seul appel avec `NkChrono` dans les deux passes à 500 images.
- **Choix** : option B, dans `src/piece/Prediction.h`.
- **Raison** : l'outil du kit borne déjà l'extrapolation (100 ms) et fait le calcul de vitesse par quaternion ; le code d'application reste mince. Résultat le 24/12/2026 : 0,0072 ms de calcul par image, cadence inchangée dans le bruit (17,232 contre 17,281 ms).

## S2 — 7 au 13 décembre 2026

### D2.1 — Le mode de déplacement

- **Problème** : l'enfant doit parcourir une pièce de 5,90 m sur 3,70 m sans casque, et son confort compte autant que la vitesse.
- **Option A** : déplacement continu à vitesse réglable.
- **Option B** : déplacement par crans, une courte téléportation de 50 cm par appui, avec un demi-tour par crans de 45°.
- **Choix** : option B pour le jalon 2. L'option A reste dans le code (`ModeDeplacement::CONTINU`) et nous la comparerons au jalon 4.
- **Raison** : le pas court supprime l'accélération, qui est la première cause du mal du transport, et chaque cran laisse une image stable, ce qui laisse à l'enfant le temps de regarder. La comparaison des deux modes est prévue au jalon 4, avec un protocole écrit avant la première passation.

### D2.2 — D'où viennent les cinq objets

- **Problème** : le minimum demande cinq objets chargés depuis des fichiers, puis saisis, posés et déplacés.
- **Option A** : cinq fichiers de modèle 3D (`.obj`) que nous exportons nous-mêmes.
- **Option B** : un fichier de données `assets/articles.txt` qui décrit les cinq articles (nom, prix, dimensions, position, rayon), chaque article étant dessiné avec des cubes du kit.
- **Choix** : option B pour les jalons 1 et 2. L'option A viendra si nous en avons le temps.
- **Raison** : le sujet nous demande déjà de lire les articles et leurs prix dans un fichier. Un seul fichier tient les prix, les tailles et les places, nous le corrigeons sans reconstruire, et nous vérifions la scène au centimètre. Les cubes du kit sont les seuls maillages sûrs tant que le chargeur de modèles n'est pas branché.

### D2.3 — Comment prendre un objet

- **Problème** : les petits objets sont serrés sur les rayons, et il faut une prise simple, prévisible et sans manette.
- **Option A** : viser un objet à la souris et cliquer.
- **Option B** : prendre l'objet le plus proche de la main, dans la longueur du bras (55 cm), avec un appui sur `ESPACE`.
- **Choix** : option B.
- **Raison** : la main est visible dans la scène, c'est le petit cube vert, et la règle du plus proche est celle de l'exercice 7 du chapitre 9, que nous avions déjà comprise. Nous avons pris 55 cm parce que c'est la longueur du bras depuis l'épaule ; avec 15 cm, il aurait fallu coller l'œil au rayon, car le corps s'arrête à 30 cm du mur. Cette règle ne dépend pas de la précision de la souris, ce qui compte pour un enfant.

### D2.4 — Quelle chaîne de construction pour le kit

- **Problème** : le kit R3D 1.1.0 est fabriqué avec clang 18 et libc++, tandis que notre poste a Jenga 2.8.2, clang 21 et libc++ 21 de MSYS2. Le premier lien échoue.
- **Option A** : forcer libc++ avec le clang 21 de MSYS2 (`-stdlib=libc++`).
- **Option B** : construire avec llvm-mingw 18, la chaîne du kit, et charger le kit par `useconfig`.
- **Choix** : option B, llvm-mingw 18.1.8, qui était déjà sur le poste.
- **Raison** : l'option A échoue sur `std::__1::bad_function_call` défini deux fois, parce que les archives du kit portent déjà une partie de libc++ ; elle ne donne de toute façon pas la même bibliothèque que le kit. L'option B donne le compilateur du constructeur du kit, donc les mêmes symboles. Comme notre Jenga 2.8.2 ne connaît pas `loadkit()`, le fichier de projet appelle `useconfig("Resources/R3D/R3D.jenga")`, la forme que le kit documente pour les Jenga plus anciens.

## S5 — 28 décembre 2026 au 3 janvier 2027

### D5.1 — Comment garder et recharger l'arrangement

- **Problème** : au jalon 5, la pièce doit se garder et se recharger. Il faut retrouver les articles à leur place et la tête à sa position, sans dépendre d'une manipulation compliquée pour un enfant de neuf ans.
- **Option A** : un fichier binaire propre à l'application, avec un numéro de version.
- **Option B** : un fichier texte `arrangement.txt` à la racine, une ligne par article (`article;nom;x_m;y_m;z_m`) puis une ligne pour la tête (`tete;x_m;z_m;lacet_rad`), enregistré par `F5` et rechargé par `F9`.
- **Choix** : option B, dans `src/piece/Sauvegarde.h`.
- **Raison** : le texte se lit et se corrige à la main, comme `assets/articles.txt` dont il reprend le séparateur point-virgule, et il ne demande aucune bibliothèque. Les règles protègent l'enfant : `F5` est refusé si un article est encore tenu en main, `F9` vide la main, et un fichier absent, incomplet ou qui porte un nom d'article inconnu ne change rien. Au rechargement, les positions sont ramenées dans les murs si elles en sortent. Le fichier est ignoré par Git, car c'est une donnée de jeu et non un livrable.
