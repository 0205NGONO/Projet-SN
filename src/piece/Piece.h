#pragma once
// Description de la pièce. Unités : mètres (1 m dans la scène = 1 m réel).
// Les cotes viennent du relevé de NKENGUE BIDZANGA Ines Bertille
// (docs/releve-mesures-ines.txt) et de docs/PIECE.md.
// Repère : X de gauche à droite le long de la façade (5,90 m),
//          Z de la façade vers le fond (3,70 m), Y vers le haut.

#include "Repere.h"

struct Ouverture {
    float depart;   // position le long du mur, depuis le coin de référence
    float bas;      // hauteur du bas, depuis le sol
    float largeur;
    float hauteur;
};

// Un bloc plein, donné par ses deux coins opposés.
struct Bloc {
    float x0, x1;
    float y0, y1;
    float z0, z1;
};

struct Piece {
    float longueur = 5.90f;   // X, façade
    float largeur  = 3.70f;   // Z, profondeur
    float hauteur  = 3.00f;   // Y
    float epaisseurMur = 0.20f;

    Ouverture portes[2];
    int nbPortes = 0;
    Ouverture fenetres[2];
    int nbFenetres = 0;

    Bloc murs[12];
    int nbMurs = 0;

    Bloc meubles[5];
    int nbMeubles = 0;
};

// Les cotes de docs/PIECE.md sont en cm.
inline Piece PieceDepuisCm(float L, float l, float H) {
    Piece p;
    p.longueur = L / 100.0f;
    p.largeur  = l / 100.0f;
    p.hauteur  = H / 100.0f;
    return p;
}

// Le mètre virtuel : une barre d'exactement 1 m posée dans la scène
// pour vérifier la pièce à 2 cm près.
inline float LongueurMetreVirtuel() { return 1.0f; }

inline Bloc BlocEntre(float x0, float x1, float y0, float y1, float z0, float z1) {
    Bloc b;
    b.x0 = x0; b.x1 = x1;
    b.y0 = y0; b.y1 = y1;
    b.z0 = z0; b.z1 = z1;
    return b;
}

inline bool AjouterBloc(Bloc* blocs, int& compte, int maximum, const Bloc& b) {
    if (compte >= maximum || b.x1 <= b.x0 || b.y1 <= b.y0 || b.z1 <= b.z0)
        return false;
    blocs[compte++] = b;
    return true;
}

// Construit les murs, le plafond et les meubles fixes de l'épicerie.
// Le sol n'est pas un bloc : c'est un plan posé à Y = 0.
inline void ConstruirePiece(Piece& p) {
    p.nbMurs = 0;
    const float e = p.epaisseurMur;
    const float L = p.longueur;
    const float l = p.largeur;
    const float H = p.hauteur;

    // Les deux portes de la façade : 1,56 m, à 1,12 m du coin gauche,
    // séparées de 0,58 m. Le retour de droite est calculé (1,08 m).
    p.portes[0] = {1.12f, 0.f, 1.56f, 1.90f};
    p.portes[1] = {3.26f, 0.f, 1.56f, 1.90f};
    p.nbPortes = 2;

    // Fenêtre du mur de gauche : 0,90 x 0,67 m, bas à 1,60 m,
    // à 0,79 m de la façade.
    p.fenetres[0] = {0.79f, 1.60f, 0.90f, 0.67f};
    p.nbFenetres = 1;

    const float f0 = p.portes[0].depart;                            // 1,12
    const float f1 = p.portes[0].depart + p.portes[0].largeur;      // 2,68
    const float f2 = p.portes[1].depart;                            // 3,26
    const float f3 = p.portes[1].depart + p.portes[1].largeur;      // 4,82
    const float hautPorte = p.portes[0].bas + p.portes[0].hauteur;  // 1,90

    // Façade (Z = 0), posée à l'extérieur pour que la cote soit intérieure.
    AjouterBloc(p.murs, p.nbMurs, 12, BlocEntre(0.f, f0, 0.f, H, -e, 0.f));
    AjouterBloc(p.murs, p.nbMurs, 12, BlocEntre(f0, f1, hautPorte, H, -e, 0.f));
    AjouterBloc(p.murs, p.nbMurs, 12, BlocEntre(f1, f2, 0.f, H, -e, 0.f));
    AjouterBloc(p.murs, p.nbMurs, 12, BlocEntre(f2, f3, hautPorte, H, -e, 0.f));
    AjouterBloc(p.murs, p.nbMurs, 12, BlocEntre(f3, L, 0.f, H, -e, 0.f));

    // Mur de gauche (X = 0), avec la fenêtre.
    const float g0 = p.fenetres[0].depart;                               // 0,79
    const float g1 = p.fenetres[0].depart + p.fenetres[0].largeur;       // 1,69
    const float basFenetre = p.fenetres[0].bas;                          // 1,60
    const float hautFenetre = p.fenetres[0].bas + p.fenetres[0].hauteur; // 2,27
    AjouterBloc(p.murs, p.nbMurs, 12, BlocEntre(-e, 0.f, 0.f, H, 0.f, g0));
    AjouterBloc(p.murs, p.nbMurs, 12, BlocEntre(-e, 0.f, 0.f, basFenetre, g0, g1));
    AjouterBloc(p.murs, p.nbMurs, 12, BlocEntre(-e, 0.f, hautFenetre, H, g0, g1));
    AjouterBloc(p.murs, p.nbMurs, 12, BlocEntre(-e, 0.f, 0.f, H, g1, l));

    // Mur du fond (Z = 3,70) et mur de droite (X = 5,90).
    AjouterBloc(p.murs, p.nbMurs, 12, BlocEntre(-e, L + e, 0.f, H, l, l + e));
    AjouterBloc(p.murs, p.nbMurs, 12, BlocEntre(L, L + e, 0.f, H, -e, l + e));

    // Plafond.
    AjouterBloc(p.murs, p.nbMurs, 12, BlocEntre(-e, L + e, H, H + e, -e, l + e));

    // Meubles fixes : comptoir, trois étagères, caisse à pain.
    // Positions déduites des photos ; les cotes de longueur et de hauteur
    // sont celles du mètre ruban (voir docs/PIECE.md).
    p.nbMeubles = 0;
    AjouterBloc(p.meubles, p.nbMeubles, 5, BlocEntre(1.20f, 3.74f, 0.f, 1.10f, 2.21f, 2.67f)); // comptoir, 2,54 m
    AjouterBloc(p.meubles, p.nbMeubles, 5, BlocEntre(0.00f, 2.22f, 0.f, 2.60f, 3.40f, 3.70f)); // fond, 2,22 m
    AjouterBloc(p.meubles, p.nbMeubles, 5, BlocEntre(2.22f, 4.84f, 0.f, 2.60f, 3.40f, 3.70f)); // fond, 2,62 m
    AjouterBloc(p.meubles, p.nbMeubles, 5, BlocEntre(5.60f, 5.90f, 0.f, 2.60f, 2.17f, 3.70f)); // droite, 1,53 m
    AjouterBloc(p.meubles, p.nbMeubles, 5, BlocEntre(4.17f, 5.55f, 0.f, 1.30f, 2.20f, 2.80f)); // caisse à pain
}

// La pièce que nous avons mesurée : l'épicerie de VR-11.
inline Piece PieceEpicerie() {
    Piece p;
    p.longueur = 5.90f;
    p.largeur  = 3.70f;
    p.hauteur  = 3.00f;
    p.epaisseurMur = 0.20f;
    ConstruirePiece(p);
    return p;
}

// Barre de 1,00 m posée au sol, dans le passage libre.
inline Bloc MetreVirtuel() {
    return BlocEntre(4.40f, 5.40f, 0.005f, 0.035f, 1.00f, 1.04f);
}

// Vérifie que les cotes utilisées sont celles du mètre ruban.
// Renvoie le plus grand écart en centimètres.
inline float EcartCotesCm(const Piece& p) {
    float ecart = Absolu(p.longueur - 5.90f);
    const float autres[] = {
        Absolu(p.largeur - 3.70f),
        Absolu(p.hauteur - 3.00f),
        Absolu(p.epaisseurMur - 0.20f),
        Absolu(p.portes[0].largeur - 1.56f),
        Absolu(p.portes[0].hauteur - 1.90f),
        Absolu((p.portes[1].depart - (p.portes[0].depart + p.portes[0].largeur)) - 0.58f),
        Absolu(p.fenetres[0].largeur - 0.90f),
        Absolu(p.fenetres[0].hauteur - 0.67f),
        Absolu(p.fenetres[0].bas - 1.60f),
        Absolu(p.fenetres[0].depart - 0.79f),
    };
    for (float v : autres)
        if (v > ecart)
            ecart = v;
    return ecart * 100.f;
}

// La pièce est déclarée juste si l'écart reste sous 2 cm.
inline bool PieceJuste2cm(const Piece& p) {
    return EcartCotesCm(p) <= 2.0f;
}
