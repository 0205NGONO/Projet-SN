// VR-11 : l'épicerie où un enfant apprend à faire les courses.
// Jalon 1 : la pièce vide aux cotes, le mètre virtuel, la tête et les deux yeux,
//           le temps d'image mesuré sur 500 images.
// Jalon 2 : cinq articles lus dans assets/articles.txt, saisis, posés, déplacés ;
//           le déplacement par crans.
// Jalon 3 : un panneau lisible posé sur le comptoir, et un son de caisse placé
//           dans la pièce (au comptoir).
// Jalon 4 : modes de mesure --mono (un seul œil), --vsync 0 (sans attente écran)
//           et --optim (sous-systèmes inutiles coupés), pour comparer.
// Jalon 5 : l'arrangement s'enregistre (F5) et se recharge (F9) dans
//           arrangement.txt.
//
// Touches (noms à vérifier dans NKEvent/NkKeyboardEvent.h du kit) :
// W / S : avancer / reculer     A / D : pas de côté
// Q / E : tourner à gauche / à droite
// ESPACE : prendre ou poser l'objet visé
// F5 : enregistrer l'arrangement   F9 : recharger l'arrangement
// ÉCHAP : fermer
//
// Arguments utiles pour les mesures (après le nom de l'exécutable) :
//   --images 500      nombre d'images de la passe
//   --mono            un seul œil (l'image gauche est copiée à droite)
//   --vsync 0|1       1 = synchronisation verticale (défaut), 0 = sans attente
//   --optim           coupe ombres, post-traitement, effets et animation
//   --prediction      prediction de pose active (NKXR, 17 ms d'avance)

#include "NKWindow/NKMain.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkKeyboardEvent.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKRHI/Core/NkDeviceFactory.h"
#include "NKRHI/Core/NkGraphicsApi.h"
#include "NKRenderer/NkRenderer.h"
#include "NKRenderer/Core/NkCamera.h"
#include "NKRenderer/Core/NkRenderGraph.h"
#include "NKRenderer/Core/NkTextureLibrary.h"
#include "NKRenderer/Materials/NkMaterialCollection.h"
#include "NKRenderer/Mesh/NkMeshSystem.h"
#include "NKRenderer/Tools/Offscreen/NkOffscreenTarget.h"
#include "NKRenderer/Tools/Render2D/NkRender2D.h"
#include "NKRenderer/Tools/Render3D/NkRender3D.h"
#include "NKRenderer/Tools/Text/NkTextRenderer.h"
#include "NKTime/NkChrono.h"

#include "piece/Piece.h"
#include "piece/Tete.h"
#include "piece/Cadence.h"
#include "piece/Prediction.h"
#include "piece/Sauvegarde.h"
#include "interaction/Articles.h"
#include "interaction/Saisie.h"
#include "interaction/Deplacement.h"
#include "interface/Panneau.h"
#include "interface/Son.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

using namespace nkentseu;
using namespace nkentseu::math;
using namespace nkentseu::renderer;

namespace {

constexpr uint32 kEyeWidth = 640;
constexpr uint32 kEyeHeight = 720;
constexpr float32 kHauteurYeux = 1.65f;
const char* kFichierArrangement = "arrangement.txt";

NkVec3f VersNk(const Point3& p) {
    return {p.x, p.y, p.z};
}

NkCamera3DData CameraOeil(const Tete& tete, int oeil, float32 aspect) {
    const Point3 position = tete.PositionOeil(oeil);
    const Point3 regard = tete.Regard();
    NkCamera3DData camera;
    camera.position = VersNk(position);
    camera.target = VersNk(position + regard);
    camera.up = {0.f, 1.f, 0.f};
    camera.fovY = tete.fov;
    camera.aspect = aspect;
    camera.nearPlane = tete.proche;
    camera.farPlane = tete.loin;
    return camera;
}

void Pave(NkRender3D* r3d, NkMeshSystem* meshes, const Bloc& b,
          NkVec3f tint, float32 roughness = 1.f) {
    const NkVec3f centre{(b.x0 + b.x1) * 0.5f, (b.y0 + b.y1) * 0.5f, (b.z0 + b.z1) * 0.5f};
    const NkVec3f taille{b.x1 - b.x0, b.y1 - b.y0, b.z1 - b.z0};

    NkDrawCall3D draw;
    draw.mesh = meshes->GetCube();
    draw.transform = NkMat4f::Translate(centre) * NkMat4f::Scale(taille);
    draw.aabb = {{centre.x - taille.x * 0.5f, centre.y - taille.y * 0.5f, centre.z - taille.z * 0.5f},
                 {centre.x + taille.x * 0.5f, centre.y + taille.y * 0.5f, centre.z + taille.z * 0.5f}};
    draw.tint = tint;
    draw.metallic = 0.f;
    draw.roughness = roughness;
    r3d->Submit(draw);
}

void PaveCentre(NkRender3D* r3d, NkMeshSystem* meshes, NkVec3f centre, NkVec3f taille,
                NkVec3f tint, float32 roughness = 1.f) {
    const Bloc b{centre.x - taille.x * 0.5f, centre.x + taille.x * 0.5f,
                 centre.y - taille.y * 0.5f, centre.y + taille.y * 0.5f,
                 centre.z - taille.z * 0.5f, centre.z + taille.z * 0.5f};
    Pave(r3d, meshes, b, tint, roughness);
}

struct EtatScene {
    Piece piece;
    float32 metreLongueur = 1.f;
    Catalogue catalogue;
    Point3 places[Catalogue::Max];
    Point3 main;
    int tenu = -1;
    Panneau panneau;
};

void SubmitScene(NkRender3D* r3d, NkMeshSystem* meshes, const EtatScene& etat) {
    const NkVec3f mur{0.78f, 0.74f, 0.68f};
    const NkVec3f bois{0.52f, 0.38f, 0.24f};
    const NkVec3f metal{0.62f, 0.64f, 0.66f};

    // Sol carrelé.
    NkDrawCall3D sol;
    sol.mesh = meshes->GetPlane();
    sol.transform = NkMat4f::Translate({etat.piece.longueur * 0.5f, 0.f, etat.piece.largeur * 0.5f}) *
                    NkMat4f::Scale({etat.piece.longueur, 1.f, etat.piece.largeur});
    sol.aabb = {{0.f, 0.f, 0.f}, {etat.piece.longueur, 0.f, etat.piece.largeur}};
    sol.castShadow = false;
    sol.tint = {0.42f, 0.36f, 0.30f};
    sol.roughness = 1.f;
    r3d->Submit(sol);

    for (int i = 0; i < etat.piece.nbMurs; ++i)
        Pave(r3d, meshes, etat.piece.murs[i], mur);

    for (int i = 0; i < etat.piece.nbMeubles; ++i)
        Pave(r3d, meshes, etat.piece.meubles[i], i == 0 ? bois : metal, 0.7f);

    // Le mètre virtuel : une barre bleue de 1,00 m, preuve à l'écran.
    Pave(r3d, meshes, MetreVirtuel(), {0.10f, 0.35f, 0.95f}, 0.3f);

    // Le panneau : un cadre sombre et une planche claire posée sur le comptoir.
    const Panneau& p = etat.panneau;
    const Bloc cadre{p.x0 - 0.03f, p.x1 + 0.03f, p.y0 - 0.03f, p.y1 + 0.03f, p.z0 + 0.02f, p.z1};
    Pave(r3d, meshes, cadre, {0.16f, 0.12f, 0.10f}, 0.8f);
    const Bloc planche{p.x0, p.x1, p.y0, p.y1, p.z0, p.z0 + 0.02f};
    Pave(r3d, meshes, planche, {0.93f, 0.90f, 0.80f}, 0.9f);

    // Les cinq articles lus dans le fichier.
    for (int i = 0; i < etat.catalogue.n; ++i) {
        if (i == etat.tenu)
            continue;
        const Article& a = etat.catalogue.articles[i];
        PaveCentre(r3d, meshes, VersNk(etat.places[i]), {a.lx, a.ly, a.lz},
                   {0.85f, 0.70f, 0.25f}, 0.8f);
    }

    // L'objet tenu suit la main.
    if (etat.tenu >= 0) {
        const Article& a = etat.catalogue.articles[etat.tenu];
        PaveCentre(r3d, meshes, VersNk(etat.places[etat.tenu]), {a.lx, a.ly, a.lz},
                   {0.90f, 0.20f, 0.20f}, 0.5f);
    }

    // La main du simulateur, visible pour comprendre la prise.
    PaveCentre(r3d, meshes, VersNk(etat.main), {0.07f, 0.07f, 0.07f}, {0.15f, 0.80f, 0.25f}, 0.4f);
}

void RenderOeil(NkRenderer* renderer, NkICommandBuffer* cmd,
                const NkCamera3DData& cameraData, const EtatScene& etat, float32 temps) {
    renderer->FlushGraphRebuilds();
    NkRender3D* r3d = renderer->GetRender3D();
    r3d->ResetFrame();
    if (NkMaterialCollection* materials = renderer->GetMaterialCollection())
        materials->Upload();

    NkSceneContext scene;
    scene.camera = NkCamera3D(cameraData);
    scene.time = temps;
    NkLightDesc lampe;
    lampe.type = NkLightType::NK_DIRECTIONAL;
    lampe.direction = {-0.4f, -1.f, -0.2f};
    lampe.color = {1.f, 0.94f, 0.84f};
    lampe.intensity = 3.f;
    lampe.castShadow = false;
    scene.lights.PushBack(lampe);

    r3d->SetIBLStrength(0.35f);
    r3d->BeginScene(scene);
    SubmitScene(r3d, renderer->GetMeshSystem(), etat);
    if (NkRenderGraph* graph = renderer->GetRenderGraph())
        graph->Execute(cmd);
}

// Dessine l'image des deux yeux, puis le texte du panneau, projeté pour chaque œil.
bool AfficherPaire(NkRenderer* ecran, NkICommandBuffer* cmd,
                   NkOffscreenTarget* gauche, NkOffscreenTarget* droite,
                   const EtatScene& etat, const Tete& tete) {
    NkRender2D* r2d = ecran->GetRender2D();
    if (r2d == nullptr)
        return false;
    r2d->Begin(cmd, kEyeWidth * 2, kEyeHeight);
    if (gauche != nullptr) {
        r2d->DrawImage(gauche->GetColorResult(), {0.f, 0.f,
                       static_cast<float32>(kEyeWidth), static_cast<float32>(kEyeHeight)});
        r2d->DrawImage(droite->GetColorResult(), {static_cast<float32>(kEyeWidth), 0.f,
                       static_cast<float32>(kEyeWidth), static_cast<float32>(kEyeHeight)});
    }

    NkTextRenderer* texte = ecran->GetTextRenderer();
    if (texte != nullptr) {
        const NkFontHandle police = texte->GetDefaultFont();
        const Panneau& p = etat.panneau;
        const float aspect = static_cast<float32>(kEyeWidth) / static_cast<float32>(kEyeHeight);
        for (int oeil = 0; oeil < 2; ++oeil) {
            const Point3 posOeil = tete.PositionOeil(oeil);
            const Point3 regard = tete.Regard();
            const float pas = p.PasLignes();
            for (int i = 0; i < Panneau::NbLignes; ++i) {
                const Point3 monde = p.PointLigne(i);
                float px = 0.f, py = 0.f;
                if (!ProjeterOeil(monde, posOeil, regard, tete.fov, aspect,
                                  static_cast<int>(kEyeWidth), static_cast<int>(kEyeHeight),
                                  oeil, px, py))
                    continue;
                const float dist = Longueur(posOeil, monde);
                // La taille du texte suit la hauteur d'une ligne du panneau
                // vue à cette distance (environ 0,11 m).
                const float pixelsParMetre = 360.f / (dist * 1.0f);
                const float taille = pas * 0.80f * pixelsParMetre;
                // Le moteur de texte compte y depuis le bas de l'image.
                const float pyBas = static_cast<float32>(kEyeHeight) - py;
                texte->DrawText({px, pyBas}, p.lignes[i], police, taille, 0x101010FFu);
            }
        }
    }
    r2d->End();
    return true;
}

// Cherche assets/articles.txt depuis la racine du dépôt ou depuis le dossier
// de l'exécutable (Build/Bin/...).
bool ChargerCatalogueProche(Catalogue& catalogue) {
    const char* chemins[] = {
        "assets/articles.txt",
        "../assets/articles.txt",
        "../../assets/articles.txt",
        "../../../assets/articles.txt",
        "../../../../assets/articles.txt",
    };
    for (const char* chemin : chemins)
        if (ChargerCatalogue(chemin, catalogue))
            return true;
    return false;
}

} // namespace

int nkmain(const NkEntryState& state) {
    // Arguments de mesure.
    int objectif = 500;
    bool mono = false;
    bool vsync = true;
    bool optim = false;
    bool predictionActive = false;
    const auto& args = state.GetArgs();
    for (int i = 1; i < args.Size(); ++i) {
        const NkString& a = args[i];
        if (a == "--mono") {
            mono = true;
        } else if (a == "--optim") {
            optim = true;
        } else if (a == "--prediction") {
            predictionActive = true;
        } else if (a == "--vsync" && i + 1 < args.Size()) {
            vsync = !(args[++i] == "0");
        } else if (a == "--images" && i + 1 < args.Size()) {
            objectif = std::atoi(args[++i].CStr());
            if (objectif < 1)
                objectif = 500;
        } else {
            std::printf("argument inconnu : %s\n", a.CStr());
        }
    }

    Piece piece = PieceEpicerie();
    std::printf("piece : %.2f x %.2f x %.2f m, %d murs, %d meubles\n",
                piece.longueur, piece.largeur, piece.hauteur,
                piece.nbMurs, piece.nbMeubles);
    std::printf("cotes : ecart %.2f cm, juste a 2 cm : %s\n",
                EcartCotesCm(piece), PieceJuste2cm(piece) ? "oui" : "non");

    EtatScene etat;
    etat.piece = piece;
    etat.metreLongueur = LongueurMetreVirtuel();
    if (!ChargerCatalogueProche(etat.catalogue)) {
        std::fprintf(stderr, "Impossible de lire assets/articles.txt\n");
        return 2;
    }
    std::printf("articles : %d\n", etat.catalogue.n);
    for (int i = 0; i < etat.catalogue.n; ++i) {
        const Article& a = etat.catalogue.articles[i];
        etat.places[i] = a.position;
        std::printf("  %s, %d FCFA, rayon %s\n", a.nom, a.prix, a.rayon);
    }

    Tete tete;
    std::printf("tete : ecart pupillaire %.1f mm, deux yeux justes : %s\n",
                tete.ecartPupillaire * 1000.f, tete.DeuxYeuxJustes() ? "oui" : "non");
    tete.SetEcartPupillaire(0.064f);
    std::printf("tete : ecart regle a %.1f mm\n", tete.ecartPupillaire * 1000.f);
    tete.SetEcartPupillaire(0.063f);

    SonPlace son;
    const bool sonPret = son.Demarrer();
    std::printf("son : %s\n", sonPret ? "moteur audio pret, ding au comptoir"
                                     : "moteur audio indisponible, jeu sans son");

    NkWindowConfig windowConfig;
    windowConfig.title = "VR-11 - l'epicerie";
    windowConfig.width = kEyeWidth * 2;
    windowConfig.height = kEyeHeight;
    windowConfig.vsync = vsync;
    NkWindow window;
    if (!window.Create(windowConfig)) {
        std::fprintf(stderr, "Impossible de creer la fenetre\n");
        return 3;
    }
    window.ShowMouse(false);
    window.CaptureMouse(true);
    window.ClipMouseToClient(true);

    NkDeviceInitInfo deviceInfo{};
    deviceInfo.surface = window.GetSurfaceDesc();
    deviceInfo.width = window.GetSize().x;
    deviceInfo.height = window.GetSize().y;
    deviceInfo.api = NkGraphicsApi::NK_GFX_API_OPENGL;
    NkIDevice* device = NkDeviceFactory::CreateForApi(deviceInfo.api, deviceInfo);
    if (device == nullptr) {
        std::fprintf(stderr, "Impossible de creer le device graphique\n");
        return 4;
    }

    NkRendererConfig screenConfig = NkRendererConfig::For2D(deviceInfo.api, deviceInfo.width, deviceInfo.height);
    screenConfig.vsync = vsync;
    NkRenderer* screen = NkRenderer::Create(device, screenConfig);
    if (screen == nullptr || !screen->Initialize()) {
        std::fprintf(stderr, "Impossible d'initialiser le renderer ecran\n");
        NkRenderer::Destroy(screen);
        NkDeviceFactory::Destroy(device);
        return 5;
    }

    NkOffscreenDesc targetDesc;
    targetDesc.width = kEyeWidth;
    targetDesc.height = kEyeHeight;
    targetDesc.hasDepth = true;
    targetDesc.hdr = false;
    targetDesc.colorFmt = NkGPUFormat::NK_RGBA8_UNORM;
    targetDesc.readable = true;
    targetDesc.readback = true;
    targetDesc.name = "VR11_OeilGauche";
    NkOffscreenTarget* leftTarget = screen->CreateOffscreen(targetDesc);
    targetDesc.name = "VR11_OeilDroit";
    NkOffscreenTarget* rightTarget = screen->CreateOffscreen(targetDesc);
    if (leftTarget == nullptr || rightTarget == nullptr) {
        std::fprintf(stderr, "Impossible de creer les deux cibles hors ecran\n");
        NkRenderer::Destroy(screen);
        NkDeviceFactory::Destroy(device);
        return 6;
    }

    NkRendererConfig sceneConfig = NkRendererConfig::ForGame(deviceInfo.api, kEyeWidth, kEyeHeight);
    sceneConfig.Disable(NK_SS_RENDER2D);
    sceneConfig.Disable(NK_SS_TEXT);
    sceneConfig.Disable(NK_SS_OVERLAY);
    sceneConfig.Enable(NK_SS_OFFSCREEN);
    sceneConfig.vsync = vsync;
    if (optim) {
        // Optimisation mesurée au jalon 4 : la scène n'utilise ni ombre, ni
        // post-traitement, ni effets, ni animation. Ces sous-systèmes coûtent
        // cher pour rien.
        sceneConfig.Disable(NK_SS_SHADOW);
        sceneConfig.Disable(NK_SS_POST_PROCESS);
        sceneConfig.Disable(NK_SS_VFX);
        sceneConfig.Disable(NK_SS_ANIMATION);
    }
    NkRenderer* leftRenderer = NkRenderer::Create(device, sceneConfig);
    NkRenderer* rightRenderer = NkRenderer::Create(device, sceneConfig);
    if (leftRenderer == nullptr || rightRenderer == nullptr ||
        !leftRenderer->Initialize() || !rightRenderer->Initialize()) {
        std::fprintf(stderr, "Impossible d'initialiser les renderers de scene\n");
        NkRenderer::Destroy(rightRenderer);
        NkRenderer::Destroy(leftRenderer);
        NkRenderer::Destroy(screen);
        NkDeviceFactory::Destroy(device);
        return 7;
    }

    leftRenderer->SetFinalColorTarget(screen->GetTextures()->GetRHIHandle(leftTarget->GetColorResult()));
    leftRenderer->SetRenderSizeOverride(kEyeWidth, kEyeHeight);
    rightRenderer->SetFinalColorTarget(screen->GetTextures()->GetRHIHandle(rightTarget->GetColorResult()));
    rightRenderer->SetRenderSizeOverride(kEyeWidth, kEyeHeight);

    Deplacement deplacement;
    Saisie saisie;
    PredictionPose prediction;
    prediction.active = predictionActive;
    if (prediction.active) {
        float attendu = 0.f;
        const float predit = PredictionPose::Verifier(attendu);
        std::printf("prediction : verification 1.000 rad/s, avance 17 ms -> %.3f rad (attendu %.3f)\n",
                    predit, attendu);
    }

    Cadence cadence;
    cadence.objectif = objectif;
    std::snprintf(cadence.mode, sizeof(cadence.mode), "%s%s%s",
                  mono ? "mono" : "stereo", optim ? "+optim" : "",
                  prediction.active ? "+prediction" : "");
    cadence.Demarrer();
    NkChrono horlogeFrame;
    NkChrono horlogePrediction;
    double dernierMs = horlogeFrame.Elapsed().ToMilliseconds();

    bool running = true;
    bool capturesFaites = false;
    uint32 frame = 0;
    auto& events = NkEvents();
    const float32 aspect = static_cast<float32>(kEyeWidth) / static_cast<float32>(kEyeHeight);
    son.Ecouter(tete);
    son.Jouer();

    while (running && !cadence.Terminee()) {
        const double maintenant = horlogeFrame.Elapsed().ToMilliseconds();
        const float32 dt = static_cast<float32>((maintenant - dernierMs) / 1000.0);
        dernierMs = maintenant;

        NkInput.NewFrame();
        NkEvent* event = nullptr;
        while (events.PollEvent(event)) {
            if (event->Is<NkWindowCloseEvent>()) {
                running = false;
                continue;
            }
            const auto* key = event->As<NkKeyPressEvent>();
            if (key == nullptr)
                continue;
            switch (key->GetKey()) {
                case NkKey::NK_ESCAPE: running = false; break;
                case NkKey::NK_W: deplacement.Avancer(piece, 1.f, 0.f, dt); break;
                case NkKey::NK_S: deplacement.Avancer(piece, -1.f, 0.f, dt); break;
                case NkKey::NK_A: deplacement.Avancer(piece, 0.f, -1.f, dt); break;
                case NkKey::NK_D: deplacement.Avancer(piece, 0.f, 1.f, dt); break;
                case NkKey::NK_Q: deplacement.Tourner(-1); break;
                case NkKey::NK_E: deplacement.Tourner(1); break;
                case NkKey::NK_F5:
                    if (saisie.tenu >= 0) {
                        std::printf("garde refusee : posez d'abord l'article tenu (ESPACE)\n");
                    } else if (EnregistrerArrangement(kFichierArrangement, etat.catalogue,
                                                      etat.places, deplacement.position,
                                                      deplacement.lacet)) {
                        std::printf("arrangement enregistre : %s (%d articles, tete %.2f %.2f %.3f)\n",
                                    kFichierArrangement, etat.catalogue.n,
                                    deplacement.position.x, deplacement.position.z,
                                    deplacement.lacet);
                    } else {
                        std::printf("garde impossible : %s\n", kFichierArrangement);
                    }
                    break;
                case NkKey::NK_F9:
                    if (RechargerArrangement(kFichierArrangement, piece, etat.catalogue,
                                             etat.places, deplacement.position,
                                             deplacement.lacet)) {
                        saisie.tenu = -1;
                        etat.tenu = -1;
                        std::printf("arrangement recharge : %s (%d articles)\n",
                                    kFichierArrangement, etat.catalogue.n);
                    } else {
                        std::printf("rechargement impossible : %s (absent ou incomplet)\n",
                                    kFichierArrangement);
                    }
                    break;
                case NkKey::NK_SPACE:
                    if (saisie.tenu < 0) {
                        if (saisie.Prendre(etat.catalogue, etat.places, tete.PositionMain())) {
                            std::printf("prise : %s\n", etat.catalogue.articles[saisie.tenu].nom);
                            son.Jouer();
                        } else {
                            std::printf("prise ratee : aucun article a moins de %.0f cm\n",
                                        saisie.portee * 100.f);
                        }
                    } else {
                        const int i = saisie.Relacher(piece, etat.places);
                        if (i >= 0) {
                            std::printf("pose : %s en (%.2f, %.2f, %.2f)\n",
                                        etat.catalogue.articles[i].nom,
                                        etat.places[i].x, etat.places[i].y, etat.places[i].z);
                            son.Jouer();
                        }
                    }
                    break;
                default: break;
            }
        }
        if (!running)
            break;

        // La souris fait tourner la tête (lacet).
        deplacement.lacet += static_cast<float32>(NkInput.MouseRawDeltaX()) * 0.0025f;
        float lacetUtilise = deplacement.lacet;
        Point3 positionUtilisee = deplacement.position;
        if (prediction.active) {
            const double debutPrediction = horlogePrediction.Elapsed().ToMilliseconds();
            prediction.Predire(deplacement.lacet, deplacement.position, maintenant,
                               lacetUtilise, positionUtilisee);
            cadence.AjouterPrediction(
                horlogePrediction.Elapsed().ToMilliseconds() - debutPrediction);
        }
        tete.position = {positionUtilisee.x, kHauteurYeux, positionUtilisee.z};
        tete.lacet = lacetUtilise;
        etat.main = tete.PositionMain();
        saisie.Suivre(etat.main, etat.places);
        etat.tenu = saisie.tenu;
        son.Ecouter(tete);

        cadence.DebutRendu();
        if (!screen->BeginFrame()) {
            std::fprintf(stderr, "BeginFrame a refuse l'image\n");
            running = false;
            break;
        }
        NkICommandBuffer* cmd = screen->GetCmd();
        NkChrono chronoOeil;
        const double debutGauche = chronoOeil.Elapsed().ToMilliseconds();
        RenderOeil(leftRenderer, cmd, CameraOeil(tete, 0, aspect), etat,
                   static_cast<float32>(frame) / 60.f);
        const double finGauche = chronoOeil.Elapsed().ToMilliseconds();
        double dtDroit = 0.0;
        if (!mono) {
            const double debutDroit = finGauche;
            RenderOeil(rightRenderer, cmd, CameraOeil(tete, 1, aspect), etat,
                       static_cast<float32>(frame) / 60.f);
            dtDroit = chronoOeil.Elapsed().ToMilliseconds() - debutDroit;
        }
        const double dtGauche = finGauche - debutGauche;
        if (!AfficherPaire(screen, cmd, leftTarget, mono ? leftTarget : rightTarget, etat, tete)) {
            std::fprintf(stderr, "Le renderer 2D n'est pas disponible\n");
            running = false;
            break;
        }
        screen->Present();
        screen->EndFrame();
        cadence.FinImage(dtGauche, dtDroit);
        ++frame;

        if (frame == 30 && !capturesFaites) {
            if (leftTarget->Capture("oeil-gauche.png") &&
                (mono || rightTarget->Capture("oeil-droit.png")))
                std::printf("captures des deux yeux ecrites\n");
            else
                std::fprintf(stderr, "Echec de capture des deux yeux\n");
            capturesFaites = true;
        }
    }

    window.CaptureMouse(false);
    window.ClipMouseToClient(false);
    window.ShowMouse(true);

    // Le nom de la machine : MESURE_MACHINE si l'utilisateur le donne, sinon
    // le nom du poste sous Windows. Une mesure sans machine ne compte pas.
    const char* machine = std::getenv("MESURE_MACHINE");
    if (machine == nullptr || machine[0] == '\0')
        machine = std::getenv("COMPUTERNAME");
    if (!cadence.EcrireRapport("cadence.txt", machine, vsync))
        std::fprintf(stderr, "Impossible d'ecrire cadence.txt\n");
    else
        std::printf("cadence : %s, %d images, moyenne %.3f ms, rendu %.3f ms, yeux %.3f ms, prediction %.4f ms (cadence.txt)\n",
                    cadence.mode, cadence.n, cadence.MoyenneMs(),
                    cadence.MoyenneRenduMs(), cadence.MoyenneOeilsMs(),
                    cadence.MoyennePredictionMs());

    if (!cadence.Terminee())
        std::printf("passe incomplete : %d images sur %d\n", cadence.n, cadence.objectif);

    son.Arreter();
    NkRenderer::Destroy(rightRenderer);
    NkRenderer::Destroy(leftRenderer);
    NkRenderer::Destroy(screen);
    NkDeviceFactory::Destroy(device);
    return 0;
}
