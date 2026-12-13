# Décisions

Une décision par semaine au moins : le problème, deux options, le choix, la raison. Les décisions sont datées et ne sont pas réécrites.

## S1 — 30 novembre au 6 décembre 2026

### D1.1 — Quel kit prendre

- **Problème** : le projet demande NKXR, NKRenderer, NKRHI et NKAudio. Trois façons de les obtenir sont proposées.
- **Option A** : charger chaque kit séparément (NKXR seul, puis NKRenderer, puis NKRHI).
- **Option B** : prendre le kit R3D 1.1.0, qui réunit les quatre et fournit un exemple VR.
- **Choix** : option B, R3D 1.1.0 du 11 décembre 2026.
- **Raison** : le sujet l'impose pour éviter les mélanges de versions ; l'exemple VR montre la boucle fenêtre → appareil → rendu → image, et le mode d'emploi est en français. Une seule version à déclarer dans le README.

### D1.2 — Le repère de la pièce

- **Problème** : les mesures sont données sans repère ; il faut un repère unique pour le plan, le code et les photos.
- **Option A** : placer l'origine au centre du sol (comme l'exercice 4 du chapitre 4).
- **Option B** : placer l'origine au coin intérieur gauche de la porte d'entrée, X le long de la façade vers la droite, Z de la façade vers le fond, Y vers le haut.
- **Choix** : option B.
- **Raison** : les mesures partent de l'entrée (« à 2,26 m de l'entrée », « à 79 cm de l'entrée »). L'origine à l'entrée rend chaque cote lisible sans addition. Le choix de mettre la façade en X vient des portes : deux portes de 1,56 m, un montant de 0,58 m et un retour de 1,12 m ne tiennent que sur les 5,90 m, pas sur les 3,70 m. Le mètre virtuel et les murs se vérifient directement en X, Y, Z.

## S2 — 7 au 13 décembre 2026

### D2.1 — Le mode de déplacement

- **Problème** : l'enfant doit parcourir une pièce de 5,90 m sur 3,70 m sans casque, et le confort compte autant que la vitesse.
- **Option A** : déplacement continu à vitesse réglable.
- **Option B** : déplacement par crans (téléportation courte, 50 cm par appui), avec demi-tour par crans de 45°.
- **Choix** : option B pour le jalon 2, l'option A reste dans le code (`ModeDeplacement::CONTINU`) et sera comparée au jalon 4.
- **Raison** : le pas court supprime l'accélération, principale cause du mal du transport ; chaque cran laisse une image stable, et l'enfant garde le contrôle. La comparaison mesurée des deux modes est prévue au jalon 4, avec le protocole écrit avant la première passation.

### D2.2 — D'où viennent les cinq objets

- **Problème** : le minimum demande cinq objets chargés depuis des fichiers, saisis, posés et déplacés.
- **Option A** : cinq fichiers de modèle 3D (`.obj`) exportés par l'équipe.
- **Option B** : un fichier de données `assets/articles.txt` qui décrit les cinq articles (nom, prix, dimensions, position, rayon) ; chaque article est dessiné avec des cubes du kit.
- **Choix** : option B pour les jalons 1 et 2 ; l'option A viendra si le temps le permet.
- **Raison** : le sujet demande déjà de lire les articles et leurs prix dans un fichier. Un seul fichier tient les prix, les tailles et les places, se corrige sans reconstruire, et permet de vérifier la scène au centimètre. Les cubes du kit sont les seuls maillages sûrs tant que le chargeur de modèles n'est pas branché.

### D2.3 — Comment prendre un objet

- **Problème** : les petits objets sont serrés sur les rayons ; il faut une prise simple et prévisible, sans manette.
- **Option A** : viser un objet et cliquer.
- **Option B** : prendre l'objet le plus proche de la main, dans la longueur du bras (55 cm), avec un appui sur `ESPACE`.
- **Choix** : option B.
- **Raison** : la main est visible dans la scène (un petit cube vert) ; la règle du plus proche est la même que dans l'exercice 7 du chapitre 9, déjà comprise par l'équipe. La portée de 55 cm est la longueur du bras depuis l'épaule ; 15 cm auraient obligé à coller l'œil au rayon, car le corps s'arrête à 30 cm du mur. La règle ne dépend pas de la précision de la souris.
