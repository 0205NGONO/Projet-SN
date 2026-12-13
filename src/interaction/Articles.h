#pragma once
// Les articles et leurs prix sont lus dans un fichier (assets/articles.txt).
// Une ligne par article :
// nom;prix_fcfa;longueur_m;hauteur_m;profondeur_m;x_m;y_m;z_m;rayon;quantite

#include <cstdio>
#include <cstring>

#include "../piece/Repere.h"

struct Article {
    char nom[32];
    char rayon[24];
    int prix = 0;        // francs CFA, en entiers
    int quantite = 0;
    float lx = 0.f, ly = 0.f, lz = 0.f;
    Point3 position;     // place initiale sur le rayon
};

struct Catalogue {
    static const int Max = 16;
    Article articles[Max];
    int n = 0;
};

inline int TotalFcfa(const Catalogue& c, const int* panier, int taille) {
    int total = 0;
    for (int i = 0; i < taille; ++i) {
        const int indice = panier[i];
        if (indice >= 0 && indice < c.n)
            total += c.articles[indice].prix;
    }
    return total;
}

inline int TrouverArticle(const Catalogue& c, const char* nom) {
    for (int i = 0; i < c.n; ++i)
        if (std::strcmp(c.articles[i].nom, nom) == 0)
            return i;
    return -1;
}

// Lit le fichier. Une virgule décimale est acceptée à la place du point.
inline bool ChargerCatalogue(const char* chemin, Catalogue& c) {
    c.n = 0;
    if (chemin == nullptr)
        return false;
    std::FILE* f = std::fopen(chemin, "r");
    if (f == nullptr)
        return false;

    char ligne[256];
    while (std::fgets(ligne, static_cast<int>(sizeof(ligne)), f) != nullptr) {
        if (ligne[0] == '#' || ligne[0] == '\n' || ligne[0] == '\r')
            continue;
        if (c.n >= Catalogue::Max)
            continue;

        Article a{};
        char nom[32] = {0};
        char rayon[24] = {0};
        int champs = std::sscanf(ligne, "%31[^;];%d;%f;%f;%f;%f;%f;%f;%23[^;];%d",
                                 nom, &a.prix,
                                 &a.lx, &a.ly, &a.lz,
                                 &a.position.x, &a.position.y, &a.position.z,
                                 rayon, &a.quantite);
        if (champs != 10)
            continue;

        std::strncpy(a.nom, nom, sizeof(a.nom) - 1);
        std::strncpy(a.rayon, rayon, sizeof(a.rayon) - 1);
        c.articles[c.n++] = a;
    }

    std::fclose(f);
    return c.n > 0;
}
