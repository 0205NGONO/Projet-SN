# La pièce : l'épicerie du quartier

## La personne servie

La pièce est faite pour Daniel, un enfant de neuf ou dix ans (accord des parents donné). Il s'en sert pour apprendre à faire les courses : trouver les rayons, repérer les produits et savoir où payer.

En une phrase, son usage est celui-ci : **il reçoit une liste et une somme, prend les articles dans les rayons et passe à la caisse ; la caisse lui dit si son budget tient et lui rend la monnaie.**

## Le repère

Nous avons pris l'origine au coin intérieur gauche de l'entrée. X va de la gauche vers la droite le long de la façade, c'est la longueur ; Z va de la façade vers le fond, c'est la profondeur ; Y va vers le haut. Dans la scène, un mètre vaut un mètre réel.

Ce repère vient des portes. Les deux portes et leurs retours ne tiennent que sur la façade de 5,90 m : deux portes de 1,56 m, un montant de 0,58 m et un retour de 1,12 m font 4,82 m, et il reste 1,08 m à droite. C'est ce calcul qui nous a dit que la façade est en X et non en Z.

## Le plan coté

![Plan de l'épicerie, à l'échelle](plan.svg)

| Cote | Mesure (cm) | Où |
|------|-------------|----|
| longueur du sol | 590 | X, le long de la façade |
| largeur du sol | 370 | Z, de la façade au fond |
| hauteur du plafond | 300 | Y |
| épaisseur du mur | 20 | murs des portes |
| largeur de la porte 1 | 156 | façade (Z = 0) |
| largeur de la porte 2 | 156 | façade (Z = 0) |
| hauteur des portes | 190 | les deux portes |
| écart entre les deux portes | 58 | montant entre les portes |
| retrait de la porte 1 | 112 | du coin gauche (X = 0) |
| retrait de la porte 2 | 108 | du coin droit, calculé : 590 − 112 − 156 − 58 − 156 |
| largeur de la fenêtre | 90 | mur de gauche (X = 0) |
| hauteur de la fenêtre | 67 | mur de gauche |
| hauteur du bas de la fenêtre | 160 | du sol |
| distance de la fenêtre à l'entrée | 79 | du mur d'entrée (Z) |
| longueur du comptoir | 254 | X, de 120 à 374 |
| largeur du comptoir | 46 | Z |
| hauteur du comptoir | 110 | du sol |
| distance du comptoir à l'entrée | 226 | de la façade (Z) |
| étagère du fond, longueur | 222 | X, de 0 à 222 |
| étagère du fond, longueur | 262 | X, de 222 à 484 |
| étagère de droite, longueur | 153 | Z, de 217 à 370 |
| hauteur des étagères | 260 | du sol |
| distance étagère au comptoir | 103 | côté vendeur ; 73 cm dans la scène, voir les notes |
| caisse à pain, longueur | 138 | X, de 417 à 555 |
| caisse à pain, hauteur | 130 | du sol |
| caisse à pain, profondeur basse | 60 | Z |
| caisse à pain, partie haute | 50 × 47 | longueur × profondeur |
| caisse à pain, côte | 56 | pan incliné |
| distance caisse à pain au mur droit | 35 | X = 555 à 590 |

Notes de mesure. Nous préférons les écrire plutôt que de les effacer :

- La somme des deux portes et de leurs retraits fait 5,94 m, soit 4 cm de plus que la longueur du sol. Nous avons calculé le montant de droite à 1,08 m pour garder la longueur mesurée de 5,90 m. L'écart de 4 cm passe dans la tolérance de 2 cm par cote, mais nous le notons quand même.
- La fenêtre a son bas à 1,60 m et son haut à 2,27 m, alors que le haut des portes est à 1,90 m. La phrase « à la même hauteur du plafond que les portes » ne peut donc pas être vraie en même temps que « à 1,60 m du sol ». Nous gardons les deux cotes de la fenêtre (bas 1,60 m, hauteur 67 cm) et le haut des portes, et nous revérifierons avec le mètre ruban au jalon 3.
- Les trois étagères (2,62 m, 2,22 m et 1,53 m) ne tiennent pas bout à bout sur un mur de 5,90 m, cela ferait 6,37 m. Sur les photos, nous voyons deux murs d'étagères : 2,22 m puis 2,62 m sur le fond, ce qui fait 4,84 m, et 1,53 m sur le mur de droite. Le placement vient des photos ; les longueurs restent celles du mètre ruban.
- Le comptoir est à 2,26 m de l'entrée et l'étagère du fond commence à 3,40 m, donc l'écart dans la scène est de 73 cm et non de 103 cm. Les 30 cm qui manquent sont la profondeur du rayon : la cote de 103 cm est prise du bord du comptoir au fond du rayon, et non à son parement. Nous revérifierons ce point au jalon 3.

## Ce que la scène reproduit

`src/piece/Piece.h` construit la pièce vide aux cotes du tableau : le sol, le plafond, les quatre murs, les deux portes de la façade et la fenêtre du mur de gauche. La fonction `EcartCotesCm()` compare les cotes utilisées à celles du tableau, et `PieceJuste2cm()` refuse un écart supérieur à 2 cm.

Pour la preuve à l'écran, nous avons posé un mètre virtuel : une barre de 1,00 m × 3 cm × 4 cm au sol, à X = 4,40 m et Z = 1,00 m. Elle est visible dans la scène.

## Les photos

Ines Bertille a pris les onze photos le 12 décembre 2026, et c'est elle aussi qui a relevé les mesures sur place. Son relevé brut est dans `docs/releve-mesures-ines.txt`, recopié tel quel, sans correction de notre part.

| Fichier | Ce qu'on voit |
|---|---|
| `photos/01-rayon-fond.jpg` | Rayon du fond, bocaux et conserves, caisse vitrée devant |
| `photos/02-frigo-et-rayons.jpg` | Frigo à boissons, rayonnages de droite, bidons d'eau |
| `photos/03-frigo-boissons.jpg` | Frigo vitré et bouteilles, à côté du rayonnage |
| `photos/04-comptoir-et-piles.jpg` | Comptoir, pilier, caisse vitrée, sacs de riz |
| `photos/05-entree-vue-exterieure.jpg` | Mur extérieur, petite fenêtre grillagée, passage de porte |
| `photos/06-interieur-table.jpg` | Table et banc, pilier, frigo, rayonnages |
| `photos/07-caisse-et-banc.jpg` | Caisse vitrée, banc de bois, mur de droite |
| `photos/08-mur-de-droite.jpg` | Mur de droite, banc, interrupteur |
| `photos/09-porte-gauche.jpg` | Porte de gauche vue de l'intérieur |
| `photos/10-deux-portes-et-table.jpg` | Les deux portes et la table |
| `photos/11-les-deux-portes.jpg` | Les deux portes, le banc, le sol carrelé |

Les photos lourdes iront dans la release v1.0 ; celles que nous affichons ici sont réduites.
