// VR-11 : l'épicerie où un enfant apprend à faire les courses.
// Jalon 1 : la pièce vide aux cotes, le mètre virtuel, la tête et les deux yeux,
//           le temps d'image mesuré sur 500 images.
// Jalon 2 : cinq articles lus dans assets/articles.txt, saisis, posés, déplacés ;
//           le déplacement par crans.
//
// Touches (noms à vérifier dans NKEvent/NkKeyboardEvent.h du kit) :
// W / S : avancer / reculer     A / D : pas de côté
// Q / E : tourner à gauche / à droite
// ESPACE : prendre ou poser l'objet visé
// ÉCHAP : fermer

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
#include "NKTime/NkChrono.h"

#include "piece/Piece.h"
#include "piece/Tete.h"
#include "piece/Cadence.h"
#include "interaction/Articles.h"
#include "interaction/Saisie.h"
#include "interaction/Deplacement.h"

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

bool AfficherPaire(NkRenderer* ecran, NkICommandBuffer* cmd,
                   NkOffscreenTarget* gauche, NkOffscreenTarget* droite) {
    NkRender2D* r2d = ecran->GetRender2D();
    if (r2d == nullptr)
        return false;
    r2d->Begin(cmd, kEyeWidth * 2, kEyeHeight);
    r2d->DrawImage(gauche->GetColorResult(), {0.f, 0.f,
                   static_cast<float32>(kEyeWidth), static_cast<float32>(kEyeHeight)});
    r2d->DrawImage(droite->GetColorResult(), {static_cast<float32>(kEyeWidth), 0.f,
                   static_cast<float32>(kEyeWidth), static_cast<float32>(kEyeHeight)});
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

int nkmain(const NkEntryState&) {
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

    NkWindowConfig windowConfig;
    windowConfig.title = "VR-11 - l'epicerie";
    windowConfig.width = kEyeWidth * 2;
    windowConfig.height = kEyeHeight;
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
    Cadence cadence;
    cadence.Demarrer();
    NkChrono horlogeFrame;
    double dernierMs = horlogeFrame.Elapsed().ToMilliseconds();

    bool running = true;
    bool capturesFaites = false;
    uint32 frame = 0;
    auto& events = NkEvents();
    const float32 aspect = static_cast<float32>(kEyeWidth) / static_cast<float32>(kEyeHeight);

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
                case NkKey::NK_SPACE:
                    if (saisie.tenu < 0) {
                        if (saisie.Prendre(etat.catalogue, etat.places, tete.PositionMain()))
                            std::printf("prise : %s\n", etat.catalogue.articles[saisie.tenu].nom);
                        else
                            std::printf("prise ratee : aucun article a moins de %.0f cm\n",
                                        saisie.portee * 100.f);
                    } else {
                        const int i = saisie.Relacher(piece, etat.places);
                        if (i >= 0)
                            std::printf("pose : %s en (%.2f, %.2f, %.2f)\n",
                                        etat.catalogue.articles[i].nom,
                                        etat.places[i].x, etat.places[i].y, etat.places[i].z);
                    }
                    break;
                default: break;
            }
        }
        if (!running)
            break;

        // La souris fait tourner la tête (lacet).
        deplacement.lacet += static_cast<float32>(NkInput.MouseRawDeltaX()) * 0.0025f;
        tete.position = {deplacement.position.x, kHauteurYeux, deplacement.position.z};
        tete.lacet = deplacement.lacet;
        etat.main = tete.PositionMain();
        saisie.Suivre(etat.main, etat.places);
        etat.tenu = saisie.tenu;

        if (!screen->BeginFrame()) {
            std::fprintf(stderr, "BeginFrame a refuse l'image\n");
            running = false;
            break;
        }
        NkICommandBuffer* cmd = screen->GetCmd();
        RenderOeil(leftRenderer, cmd, CameraOeil(tete, 0, aspect), etat,
                   static_cast<float32>(frame) / 60.f);
        RenderOeil(rightRenderer, cmd, CameraOeil(tete, 1, aspect), etat,
                   static_cast<float32>(frame) / 60.f);
        if (!AfficherPaire(screen, cmd, leftTarget, rightTarget)) {
            std::fprintf(stderr, "Le renderer 2D n'est pas disponible\n");
            running = false;
            break;
        }
        screen->Present();
        screen->EndFrame();
        cadence.FinImage();
        ++frame;

        if (frame == 30 && !capturesFaites) {
            if (leftTarget->Capture("oeil-gauche.png") && rightTarget->Capture("oeil-droit.png"))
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
    if (!cadence.EcrireRapport("cadence.txt", machine))
        std::fprintf(stderr, "Impossible d'ecrire cadence.txt\n");
    else
        std::printf("cadence : %d images, moyenne %.3f ms (cadence.txt)\n",
                    cadence.n, cadence.MoyenneMs());

    if (!cadence.Terminee())
        std::printf("passe incomplete : %d images sur %d\n", cadence.n, cadence.objectif);

    NkRenderer::Destroy(rightRenderer);
    NkRenderer::Destroy(leftRenderer);
    NkRenderer::Destroy(screen);
    NkDeviceFactory::Destroy(device);
    return 0;
}
