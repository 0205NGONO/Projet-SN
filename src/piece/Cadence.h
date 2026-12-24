#pragma once
// Temps d'image. Le chronomètre est celui du kit (NKTime/NkChrono.h).
// Deux mesures sont gardées :
//   - la cadence d'image complète (boucle + Present + attente de l'écran) ;
//   - le temps de travail de rendu (BeginFrame -> Present, hors attente
//     d'écran), pour comparer stéréo/mono et avant/après optimisation.

#include "NKTime/NkChrono.h"

#include <cstdio>
#include <cstring>

struct Cadence {
    nkentseu::NkChrono horloge;
    double dernierMs = 0.0;
    double somme = 0.0;
    int n = 0;
    int objectif = 500;
    // Étiquette de la passe : stereo, mono, optimisation, etc.
    char mode[64] = "stereo";

    // Temps de rendu par image (ms), mesuré autour de BeginFrame..Present.
    nkentseu::NkChrono horlogeRendu;
    double debutRenduMs = 0.0;
    double sommeRendu = 0.0;
    double sommeStereo = 0.0; // temps des deux yeux seuls
    double sommeMono = 0.0;   // temps d'un œil seul
    double sommePrediction = 0.0; // calcul de la prédiction de pose (ms)

    void Demarrer() {
        dernierMs = horloge.Elapsed().ToMilliseconds();
        somme = 0.0;
        n = 0;
        sommeRendu = 0.0;
        sommeStereo = 0.0;
        sommeMono = 0.0;
        sommePrediction = 0.0;
    }

    void AjouterPrediction(double ms) { sommePrediction += ms; }

    void DebutRendu() { debutRenduMs = horlogeRendu.Elapsed().ToMilliseconds(); }

    // dtOeil1 et dtOeil2 : durées des deux rendus d'œil, en ms (0 si mono).
    void FinImage(double dtOeilGaucheMs = 0.0, double dtOeilDroitMs = 0.0) {
        const double maintenant = horloge.Elapsed().ToMilliseconds();
        somme += maintenant - dernierMs;
        dernierMs = maintenant;
        const double finRendu = horlogeRendu.Elapsed().ToMilliseconds();
        sommeRendu += finRendu - debutRenduMs;
        sommeStereo += dtOeilGaucheMs + dtOeilDroitMs;
        sommeMono += dtOeilGaucheMs;
        ++n;
    }

    double MoyenneMs() const { return n ? somme / n : 0.0; }
    double MoyenneRenduMs() const { return n ? sommeRendu / n : 0.0; }
    double MoyenneOeilsMs() const { return n ? sommeStereo / n : 0.0; }
    double MoyenneUnOeilMs() const { return n ? sommeMono / n : 0.0; }
    double MoyennePredictionMs() const { return n ? sommePrediction / n : 0.0; }

    bool Terminee() const { return n >= objectif; }

    // Preuve écrite pour MESURES.md : la machine, le mode, le nombre d'images
    // et les moyennes.
    bool EcrireRapport(const char* chemin, const char* machine, bool vsync) const {
        if (chemin == nullptr)
            return false;
        std::FILE* f = std::fopen(chemin, "w");
        if (f == nullptr)
            return false;
        if (machine == nullptr || machine[0] == '\0')
            machine = "poste non nomme";
        std::fprintf(f, "machine=%s\n", machine);
        std::fprintf(f, "mode=%s\n", mode);
        std::fprintf(f, "vsync=%d\n", vsync ? 1 : 0);
        std::fprintf(f, "images=%d\n", n);
        std::fprintf(f, "moyenne_ms=%.4f\n", MoyenneMs());
        std::fprintf(f, "rendu_ms=%.4f\n", MoyenneRenduMs());
        std::fprintf(f, "yeux_ms=%.4f\n", MoyenneOeilsMs());
        std::fprintf(f, "oeil_gauche_ms=%.4f\n", MoyenneUnOeilMs());
        std::fprintf(f, "prediction_ms=%.6f\n", MoyennePredictionMs());
        std::fprintf(f, "objectif=%d\n", objectif);
        const bool ok = std::fclose(f) == 0;
        return ok;
    }
};
