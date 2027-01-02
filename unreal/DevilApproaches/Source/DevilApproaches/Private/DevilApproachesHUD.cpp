#include "DevilApproachesHUD.h"
#include "DebugRuntimeApiSubsystem.h"
#include "DungeonAudioSubsystem.h"
#include "DungeonPlayerController.h"
#include "DungeonSimSubsystem.h"
#include "UI/DevilUnitCatalog.h"
#include "UI/SDevilApproachesRootWidget.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "TextureResource.h"

namespace
{
    constexpr int32 kMinimapTexSize = 128;

    float ComputeUILubDubAlpha(float TimeSec)
    {
        const float BeatPeriod = 1.25f;
        const float BeatPhase = FMath::Fmod(TimeSec, BeatPeriod);
        const float Lub = FMath::Exp(-FMath::Square((BeatPhase - 0.14f) / 0.08f));
        const float Dub = 0.72f * FMath::Exp(-FMath::Square((BeatPhase - 0.36f) / 0.09f));
        return FMath::Clamp(Lub + Dub, 0.0f, 1.0f);
    }

    FName RoomAnimLookupKey(devil::core::RoomType Type)
    {
        switch (Type)
        {
            case devil::core::RoomType::DungeonHeart:      return TEXT("Room_DungeonHeart");
            case devil::core::RoomType::Treasury:          return TEXT("Room_Treasury");
            case devil::core::RoomType::Stockpile:         return TEXT("Room_Stockpile");
            case devil::core::RoomType::Lair:              return TEXT("Room_Lair");
            case devil::core::RoomType::AnimalPen:         return TEXT("Room_AnimalPen");
            case devil::core::RoomType::FeedHall:          return TEXT("Room_FeedHall");
            case devil::core::RoomType::TrainingChamber:   return TEXT("Room_TrainingChamber");
            case devil::core::RoomType::Archive:           return TEXT("Room_Archive");
            case devil::core::RoomType::Forge:             return TEXT("Room_Forge");
            case devil::core::RoomType::Infirmary:         return TEXT("Room_Infirmary");
            case devil::core::RoomType::GuardPost:         return TEXT("Room_GuardPost");
            case devil::core::RoomType::RitualChamber:     return TEXT("Room_RitualChamber");
            case devil::core::RoomType::Gatehouse:         return TEXT("Room_Gatehouse");
            case devil::core::RoomType::RecruitmentPortal: return TEXT("Room_RecruitmentPortal");
            case devil::core::RoomType::Prison:            return TEXT("Room_Prison");
            default:                                       return TEXT("Room_DungeonHeart");
        }
    }
}

ADevilApproachesHUD::ADevilApproachesHUD()
{
    PrimaryActorTick.bCanEverTick = true;
}

void ADevilApproachesHUD::BeginPlay()
{
    Super::BeginPlay();

    EnsureResourcesLoaded();

    if (!RootWidget.IsValid())
    {
        RootWidget = SNew(SDevilApproachesRootWidget)
            .OwnerHUD(this)
            .Resources(&UIResources);
    }

    if (!bViewportWidgetAdded && RootWidget.IsValid() && GEngine && GEngine->GameViewport)
    {
        // Mount directly onto GameViewport (SGameLayerManager already supplies the single SDPIScaler)
        GEngine->GameViewport->AddViewportWidgetContent(RootWidget.ToSharedRef(), 10);
        bViewportWidgetAdded = true;
    }

    if (UGameInstance* GI = GetGameInstance())
    {
        if (const UDungeonSimSubsystem* SimSub = GI->GetSubsystem<UDungeonSimSubsystem>())
        {
            const auto& Grid = SimSub->GetSim().grid();
            WorldGridWidth = FMath::Max(1, Grid.width());
            WorldGridHeight = FMath::Max(1, Grid.height());
            WorldTileCm = static_cast<float>(Grid.tileSizeCm());
        }
    }
}

void ADevilApproachesHUD::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (bViewportWidgetAdded && RootWidget.IsValid() && GEngine && GEngine->GameViewport)
    {
        GEngine->GameViewport->RemoveViewportWidgetContent(RootWidget.ToSharedRef());
    }
    bViewportWidgetAdded = false;
    RootWidget.Reset();

    Super::EndPlay(EndPlayReason);
}

void ADevilApproachesHUD::EnsureResourcesLoaded()
{
    if (bResourcesLoaded) return;
    bResourcesLoaded = true;

    auto LoadTex = [this](FName Key, const TCHAR* AssetPath) -> UTexture2D*
    {
        if (UTexture2D* Tex = LoadObject<UTexture2D>(nullptr, AssetPath))
        {
            CachedTextures.Add(Key, Tex);
            UIResources.Textures.Add(Key, Tex);
            return Tex;
        }
        return nullptr;
    };

    // OFL Fonts
    GothicSerifFont = LoadObject<UFont>(nullptr, TEXT("/Game/DevilApproaches/UI/Fonts/F_HudSerif.F_HudSerif"));
    if (!GothicSerifFont)
    {
        GothicSerifFont = LoadObject<UFont>(nullptr, TEXT("/Game/DevilApproaches/UI/Fonts/F_GothicSerif.F_GothicSerif"));
    }
    GothicTabularFont = LoadObject<UFont>(nullptr, TEXT("/Game/DevilApproaches/UI/Fonts/F_GothicTabular.F_GothicTabular"));
    UIResources.SerifFont = GothicSerifFont.Get();
    UIResources.TabularFont = GothicTabularFont.Get();

    // Chrome
    LoadTex(TEXT("UI_TopBar_Gothic"),     TEXT("/Game/DevilApproaches/UI/Chrome/UI_TopBar_Gothic.UI_TopBar_Gothic"));
    LoadTex(TEXT("UI_Panel_Frame"),       TEXT("/Game/DevilApproaches/UI/Chrome/UI_Panel_Frame.UI_Panel_Frame"));
    LoadTex(TEXT("UI_Button_Normal"),     TEXT("/Game/DevilApproaches/UI/Chrome/UI_Button_Normal.UI_Button_Normal"));
    LoadTex(TEXT("UI_Button_Hover"),      TEXT("/Game/DevilApproaches/UI/Chrome/UI_Button_Hover.UI_Button_Hover"));
    LoadTex(TEXT("UI_Button_Active"),     TEXT("/Game/DevilApproaches/UI/Chrome/UI_Button_Active.UI_Button_Active"));
    LoadTex(TEXT("UI_Sidebar_Clasp"),     TEXT("/Game/DevilApproaches/UI/Chrome/UI_Sidebar_Clasp.UI_Sidebar_Clasp"));
    LoadTex(TEXT("UI_BloodDrip_Sheet"),   TEXT("/Game/DevilApproaches/UI/Chrome/UI_BloodDrip_Sheet.UI_BloodDrip_Sheet"));
    LoadTex(TEXT("UI_BloodPool_Divider"), TEXT("/Game/DevilApproaches/UI/Chrome/UI_BloodPool_Divider.UI_BloodPool_Divider"));

    // Resource Icons
    LoadTex(TEXT("ICO_Gold"),    TEXT("/Game/DevilApproaches/UI/Icons/ICO_Gold.ICO_Gold"));
    LoadTex(TEXT("ICO_Stone"),   TEXT("/Game/DevilApproaches/UI/Icons/ICO_Stone.ICO_Stone"));
    LoadTex(TEXT("ICO_Ore"),     TEXT("/Game/DevilApproaches/UI/Icons/ICO_Ore.ICO_Ore"));
    LoadTex(TEXT("ICO_Wood"),    TEXT("/Game/DevilApproaches/UI/Icons/ICO_Wood.ICO_Wood"));
    LoadTex(TEXT("ICO_Food"),    TEXT("/Game/DevilApproaches/UI/Icons/ICO_Food.ICO_Food"));
    LoadTex(TEXT("ICO_Water"),   TEXT("/Game/DevilApproaches/UI/Icons/ICO_Water.ICO_Water"));
    LoadTex(TEXT("ICO_Essence"), TEXT("/Game/DevilApproaches/UI/Icons/ICO_Essence.ICO_Essence"));
    LoadTex(TEXT("ICO_Crew"),    TEXT("/Game/DevilApproaches/UI/Icons/ICO_Crew.ICO_Crew"));

    static const TCHAR* const ReferenceParts[] = {
        TEXT("Rail"), TEXT("Drawer"), TEXT("Objectives"), TEXT("Plaque"), TEXT("PlaqueActive"),
        TEXT("Session"), TEXT("SessionActive"), TEXT("Menu"), TEXT("Tiles"), TEXT("Nameplate"),
        TEXT("Gold"), TEXT("Stone"), TEXT("Ore"), TEXT("Wood"), TEXT("Food"), TEXT("Water"),
        TEXT("Essence"), TEXT("Delver"), TEXT("Ironclad"), TEXT("Arbalest"),
    };
    for (const TCHAR* Part : ReferenceParts)
    {
        const FString Name = FString::Printf(TEXT("HUD_Reference_%s"), Part);
        LoadTex(FName(*Name), *FString::Printf(TEXT("/Game/DevilApproaches/UI/Reference/%s.%s"), *Name, *Name));
    }

    // 15+ Unit Portrait Combined & Split Layers driven by unit_portraits.json / UnitCatalog
    const FDevilUnitCatalog& Catalog = FDevilUnitCatalog::Get();
    for (const FDevilUnitCatalogEntry& Entry : Catalog.GetUnits())
    {
        if (!Entry.PortraitAsset.IsNone())
        {
            const FString S = Entry.PortraitAsset.ToString();
            LoadTex(Entry.PortraitAsset, *FString::Printf(TEXT("/Game/DevilApproaches/UI/IconsAnim/%s.%s"), *S, *S));
        }
        if (!Entry.InnerAsset.IsNone())
        {
            const FString S = Entry.InnerAsset.ToString();
            LoadTex(Entry.InnerAsset, *FString::Printf(TEXT("/Game/DevilApproaches/UI/Portraits/%s.%s"), *S, *S));
        }
        if (!Entry.RingAsset.IsNone())
        {
            const FString S = Entry.RingAsset.ToString();
            LoadTex(Entry.RingAsset, *FString::Printf(TEXT("/Game/DevilApproaches/UI/Portraits/%s.%s"), *S, *S));
        }
        if (!Entry.BreakoutAsset.IsNone())
        {
            const FString S = Entry.BreakoutAsset.ToString();
            LoadTex(Entry.BreakoutAsset, *FString::Printf(TEXT("/Game/DevilApproaches/UI/Portraits/%s.%s"), *S, *S));
        }
    }

    // 15 Room Animated Icon Sheets
    for (const devil::core::RoomType Rt : devil::core::RosterUtils::allRoomTypes())
    {
        const FName Key = RoomAnimLookupKey(Rt);
        const FString AssetName = FString::Printf(TEXT("ICO_ANIM_%s"), *Key.ToString());
        LoadTex(Key, *FString::Printf(TEXT("/Game/DevilApproaches/UI/IconsAnim/%s.%s"), *AssetName, *AssetName));
    }

    // MD_UI MaterialInstanceDynamics (GC-retained in UPROPERTY(Transient) fields)
    auto MakeMID = [this](const TCHAR* MatPath) -> UMaterialInstanceDynamic*
    {
        if (UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr, MatPath))
        {
            return UMaterialInstanceDynamic::Create(BaseMat, this);
        }
        return nullptr;
    };

    const TCHAR* ObsidianPath = TEXT("/Game/DevilApproaches/UI/Materials/M_UI_ObsidianFrame.M_UI_ObsidianFrame");
    TopBarFrameMID = MakeMID(ObsidianPath);
    SidebarFrameMID = MakeMID(ObsidianPath);
    ObjectivesFrameMID = MakeMID(ObsidianPath);
    ModalFrameMID = MakeMID(ObsidianPath);
    TooltipFrameMID = MakeMID(ObsidianPath);

    if (ObjectivesFrameMID)
    {
        ObjectivesFrameMID->SetScalarParameterValue(TEXT("BackgroundAlpha"), 0.88f);
    }

    GoldGlimmerMID = MakeMID(TEXT("/Game/DevilApproaches/UI/Materials/M_UI_GoldGlimmer.M_UI_GoldGlimmer"));
    if (GoldGlimmerMID)
    {
        UTexture2D* GoldTex = CachedTextures.FindRef(TEXT("HUD_Reference_Gold")).Get();
        if (!GoldTex)
        {
            GoldTex = CachedTextures.FindRef(TEXT("ICO_Gold")).Get();
        }
        if (GoldTex)
        {
            GoldGlimmerMID->SetTextureParameterValue(TEXT("IconTexture"), GoldTex);
        }
    }

    BloodVialMID = MakeMID(TEXT("/Game/DevilApproaches/UI/Materials/M_UI_BloodVial.M_UI_BloodVial"));

    const TCHAR* DripPath = TEXT("/Game/DevilApproaches/UI/Materials/M_UI_BloodDrip.M_UI_BloodDrip");
    TopBarBloodDripMID = MakeMID(DripPath);
    SidebarBloodDripMID = MakeMID(DripPath);
    ModalBloodDripMID = MakeMID(DripPath);
    if (SidebarBloodDripMID)
    {
        SidebarBloodDripMID->SetScalarParameterValue(TEXT("DropCount"), 3.0f);
    }

    const TCHAR* PlaquePath = TEXT("/Game/DevilApproaches/UI/Materials/M_UI_BuildPlaque.M_UI_BuildPlaque");
    MenuPlaqueMID = MakeMID(PlaquePath);
    TilesPlaqueMID = MakeMID(PlaquePath);
    auto SetPlaqueArt = [this](UMaterialInstanceDynamic* MID, FName Normal, FName Active)
    {
        if (!MID) return;
        if (UTexture2D* Texture = CachedTextures.FindRef(Normal).Get())
        {
            MID->SetTextureParameterValue(TEXT("ReferenceNormal"), Texture);
        }
        if (UTexture2D* Texture = CachedTextures.FindRef(Active).Get())
        {
            MID->SetTextureParameterValue(TEXT("ReferenceActive"), Texture);
        }
    };
    SetPlaqueArt(MenuPlaqueMID, TEXT("HUD_Reference_Menu"), TEXT("HUD_Reference_Menu"));
    SetPlaqueArt(TilesPlaqueMID, TEXT("HUD_Reference_Tiles"), TEXT("HUD_Reference_Tiles"));
    BuildPlaqueMIDs.Reset();
    for (int32 i = 0; i < 6; ++i)
    {
        BuildPlaqueMIDs.Add(MakeMID(PlaquePath));
    }
    SessionButtonMIDs.Reset();
    for (int32 i = 0; i < 4; ++i)
    {
        SessionButtonMIDs.Add(MakeMID(PlaquePath));
        SetPlaqueArt(SessionButtonMIDs.Last(), TEXT("HUD_Reference_Session"), TEXT("HUD_Reference_SessionActive"));
    }

    const TCHAR* MedallionPath = TEXT("/Game/DevilApproaches/UI/Materials/M_UI_MedallionPortrait.M_UI_MedallionPortrait");
    MedallionPortraitMIDs.Reset();
    for (const FDevilUnitCatalogEntry& Entry : Catalog.GetUnits())
    {
        if (UMaterialInstanceDynamic* MID = MakeMID(MedallionPath))
        {
            if (UTexture2D* InnerTex = CachedTextures.FindRef(Entry.InnerAsset).Get())
            {
                MID->SetTextureParameterValue(TEXT("PortraitTex"), InnerTex);
            }
            MID->SetScalarParameterValue(TEXT("HoverGlow"), 0.0f);
            MedallionPortraitMIDs.Add(static_cast<int32>(Entry.Species), MID);
        }
    }

    // Dynamic PF_B8G8R8A8 Minimap UTexture2D (GC-retained)
    MinimapTexture = UTexture2D::CreateTransient(kMinimapTexSize, kMinimapTexSize, PF_B8G8R8A8);
    if (MinimapTexture)
    {
        MinimapTexture->SRGB = true;
        MinimapTexture->Filter = TF_Nearest;
        MinimapTexture->UpdateResource();
    }
    MinimapPixelBuffer.SetNumZeroed(kMinimapTexSize * kMinimapTexSize * 4);

    // Wire raw pointers & create Slate brushes
    UIResources.TopBarFrameMID = TopBarFrameMID.Get();
    UIResources.SidebarFrameMID = SidebarFrameMID.Get();
    UIResources.ObjectivesFrameMID = ObjectivesFrameMID.Get();
    UIResources.ModalFrameMID = ModalFrameMID.Get();
    UIResources.TooltipFrameMID = TooltipFrameMID.Get();
    UIResources.GoldGlimmerMID = GoldGlimmerMID.Get();
    UIResources.BloodVialMID = BloodVialMID.Get();
    UIResources.TopBarBloodDripMID = TopBarBloodDripMID.Get();
    UIResources.SidebarBloodDripMID = SidebarBloodDripMID.Get();
    UIResources.ModalBloodDripMID = ModalBloodDripMID.Get();

    UIResources.BuildPlaqueMIDs.Reset();
    for (const auto& P : BuildPlaqueMIDs) UIResources.BuildPlaqueMIDs.Add(P.Get());
    UIResources.SessionButtonMIDs.Reset();
    for (const auto& P : SessionButtonMIDs) UIResources.SessionButtonMIDs.Add(P.Get());
    UIResources.MenuPlaqueMID = MenuPlaqueMID.Get();
    UIResources.TilesPlaqueMID = TilesPlaqueMID.Get();
    UIResources.MedallionPortraitMIDs.Reset();
    for (const auto& Pair : MedallionPortraitMIDs) UIResources.MedallionPortraitMIDs.Add(Pair.Key, Pair.Value.Get());
    UIResources.MinimapTexture = MinimapTexture.Get();

    UIResources.InitializeBrushes();
}

void ADevilApproachesHUD::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    UGameInstance* GI = GetGameInstance();
    UDungeonSimSubsystem* SimSub = GI ? GI->GetSubsystem<UDungeonSimSubsystem>() : nullptr;
    UDebugRuntimeApiSubsystem* ApiSub = GI ? GI->GetSubsystem<UDebugRuntimeApiSubsystem>() : nullptr;
    ADungeonPlayerController* PC = Cast<ADungeonPlayerController>(PlayerOwner);

    if (SimSub)
    {
        bShowCrewRoster = SimSub->IsCrewRosterOpen();
        bShowDebugQueueOverlay = SimSub->IsDebugQueueOverlayOpen();

        const bool bCollapsed = SimSub->IsSidebarCollapsed();
        SidebarReveal = FMath::FInterpConstantTo(
            SidebarReveal,
            bCollapsed ? 0.0f : 1.0f,
            DeltaSeconds,
            1.0f / DevilUI::kSidebarRevealDurationSec);

        if (!SimSub->IsEffectivePaused())
        {
            const float SpeedMult = FMath::Max(0.0f, static_cast<float>(SimSub->GetSim().speedMultiplier()));
            const float SimStep = DeltaSeconds * SpeedMult;
            HeartSimTimeAccum += SimStep;
            const float PulseAlpha = ComputeUILubDubAlpha(HeartSimTimeAccum);
            HeartFlowPhaseAccum += SimStep * (0.55f + 0.95f * PulseAlpha);
        }
    }

    UpdateMinimapTexture(DeltaSeconds);

    const float WorldTimeSec = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
    const bool bShowToast = !ToastMessage.IsEmpty() && (WorldTimeSec < ToastExpireTime);
    const int32 ActiveToolIndex = PC ? static_cast<int32>(PC->GetActiveTool()) : 0;

    if (RootWidget.IsValid())
    {
        RootWidget->UpdateFromHUD(
            this,
            SimSub,
            ApiSub,
            PC,
            static_cast<uint8>(FlowState),
            IntroShotIndex,
            ObjectiveText,
            ToastMessage,
            bShowToast,
            SidebarReveal,
            HeartFlowPhaseAccum,
            ComputeUILubDubAlpha(HeartSimTimeAccum),
            ActiveToolIndex,
            WorldGridWidth,
            WorldGridHeight,
            WorldTileCm,
            DeltaSeconds,
            WorldTimeSec);
    }
}

void ADevilApproachesHUD::DrawHUD()
{
    Super::DrawHUD();
}

void ADevilApproachesHUD::UpdateMinimapTexture(float DeltaSeconds)
{
    MinimapRefreshAccum += DeltaSeconds;
    if (MinimapRefreshAccum < 0.08f) return;
    MinimapRefreshAccum = 0.0f;

    if (!MinimapTexture || MinimapPixelBuffer.Num() != kMinimapTexSize * kMinimapTexSize * 4) return;
    UGameInstance* GI = GetGameInstance();
    const UDungeonSimSubsystem* SimSub = GI ? GI->GetSubsystem<UDungeonSimSubsystem>() : nullptr;
    if (!SimSub) return;

    const auto& Sim = SimSub->GetSim();
    const auto& Grid = Sim.grid();
    const int32 GW = FMath::Max(1, Grid.width());
    const int32 GH = FMath::Max(1, Grid.height());
    const ADungeonPlayerController* PC = Cast<ADungeonPlayerController>(PlayerOwner);

    auto SetPx = [this](int32 PX, int32 PY, uint8 R, uint8 G, uint8 B, uint8 A = 255)
    {
        if (PX < 0 || PX >= kMinimapTexSize || PY < 0 || PY >= kMinimapTexSize) return;
        const int32 Idx = (PY * kMinimapTexSize + PX) * 4;
        MinimapPixelBuffer[Idx + 0] = B;
        MinimapPixelBuffer[Idx + 1] = G;
        MinimapPixelBuffer[Idx + 2] = R;
        MinimapPixelBuffer[Idx + 3] = A;
    };

    auto DrawDiamond = [&SetPx](int32 CX, int32 CY, int32 Radius, uint8 R, uint8 G, uint8 B)
    {
        for (int32 dy = -Radius; dy <= Radius; ++dy)
        {
            for (int32 dx = -Radius; dx <= Radius; ++dx)
            {
                if (FMath::Abs(dx) + FMath::Abs(dy) <= Radius)
                {
                    SetPx(CX + dx, CY + dy, R, G, B);
                }
            }
        }
    };

    for (int32 py = 0; py < kMinimapTexSize; ++py)
    {
        const int32 gy = FMath::Clamp(GH - 1 - (py * GH) / kMinimapTexSize, 0, GH - 1);
        for (int32 px = 0; px < kMinimapTexSize; ++px)
        {
            const int32 gx = FMath::Clamp((px * GW) / kMinimapTexSize, 0, GW - 1);
            const devil::core::Material M = Grid.getMaterial(gx, gy);
            const devil::core::RoomId Rid = Grid.getRoomId(gx, gy);

            uint8 R = 10, G = 11, B = 15;
            if (Rid != 0)
            {
                if (const devil::core::RoomInstance* Room = Sim.rooms().getRoom(Rid))
                {
                    switch (Room->type)
                    {
                        case devil::core::RoomType::Treasury:        R = 242; G = 199; B = 77;  break;
                        case devil::core::RoomType::Stockpile:       R = 178; G = 132; B = 78;  break;
                        case devil::core::RoomType::Lair:            R = 191; G = 97;  B = 41;  break;
                        case devil::core::RoomType::AnimalPen:       R = 92;  G = 209; B = 87;  break;
                        case devil::core::RoomType::TrainingChamber: R = 204; G = 46;  B = 46;  break;
                        case devil::core::RoomType::Archive:         R = 87;  G = 158; B = 250; break;
                        case devil::core::RoomType::DungeonHeart:    R = 224; G = 51;  B = 41;  break;
                        default:                                     R = 140; G = 120; B = 96;  break;
                    }
                }
            }
            else if (M == devil::core::Material::Empty || M == devil::core::Material::FungalGround || M == devil::core::Material::Rubble)
            {
                R = 60; G = 53; B = 48;
            }
            else if (M == devil::core::Material::OreVein)
            {
                R = 242; G = 148; B = 36;
            }
            else if (M == devil::core::Material::WaterSeep)
            {
                R = 51; G = 115; B = 184;
            }
            else if (M == devil::core::Material::Lava || M == devil::core::Material::Breach)
            {
                R = 230; G = 51; B = 26;
            }

            SetPx(px, py, R, G, B);
        }
    }

    auto TileToPx = [GW, GH](float Tx, float Ty) -> FIntPoint
    {
        const int32 PX = FMath::Clamp(FMath::RoundToInt((Tx / static_cast<float>(GW)) * kMinimapTexSize), 0, kMinimapTexSize - 1);
        const int32 PY = FMath::Clamp(kMinimapTexSize - 1 - FMath::RoundToInt((Ty / static_cast<float>(GH)) * kMinimapTexSize), 0, kMinimapTexSize - 1);
        return FIntPoint(PX, PY);
    };

    const auto HC = Sim.genReport().heartCoord;
    const FIntPoint HeartPx = TileToPx(static_cast<float>(HC.x) + 0.5f, static_cast<float>(HC.y) + 0.5f);
    DrawDiamond(HeartPx.X, HeartPx.Y, 4, 245, 58, 46);

    for (const auto& [eid, creature] : Sim.creatures())
    {
        if (!creature.isAlive() || creature.hasLeft()) continue;
        float TX = static_cast<float>(HC.x) + 0.5f;
        float TY = static_cast<float>(HC.y) + 0.5f;
        const devil::core::JobId Jid = Sim.scheduler().activeJobForWorker(eid);
        if (const devil::core::JobRecord* Job = Jid ? Sim.scheduler().getJob(Jid) : nullptr)
        {
            TX = static_cast<float>(Job->target.x) + 0.5f;
            TY = static_cast<float>(Job->target.y) + 0.5f;
        }
        const FIntPoint CPx = TileToPx(TX, TY);
        DrawDiamond(CPx.X, CPx.Y, 2, 110, 242, 255);
    }

    for (const auto& Raider : Sim.activeRaiders())
    {
        if (Raider.hp <= 0) continue;
        DrawDiamond(HeartPx.X + 4, HeartPx.Y - 4, 2, 255, 32, 32);
    }

    if (PC)
    {
        const FVector Focus = PC->GetCameraFocusPoint();
        const float TileCm = FMath::Max(10.0f, static_cast<float>(Grid.tileSizeCm()));
        const FIntPoint FPx = TileToPx(Focus.X / TileCm, Focus.Y / TileCm);
        const int32 Half = 6;
        for (int32 d = -Half; d <= Half; ++d)
        {
            SetPx(FPx.X + d, FPx.Y - Half, 214, 152, 72);
            SetPx(FPx.X + d, FPx.Y + Half, 214, 152, 72);
            SetPx(FPx.X - Half, FPx.Y + d, 214, 152, 72);
            SetPx(FPx.X + Half, FPx.Y + d, 214, 152, 72);
        }
    }

    if (FTextureResource* Res = MinimapTexture->GetResource())
    {
        static FUpdateTextureRegion2D Region(0, 0, 0, 0, kMinimapTexSize, kMinimapTexSize);
        MinimapTexture->UpdateTextureRegions(0, 1, &Region, kMinimapTexSize * 4, 4, MinimapPixelBuffer.GetData());
    }
}

void ADevilApproachesHUD::ShowToast(const FString& Message, float DurationSeconds)
{
    ToastMessage = Message;
    if (UWorld* W = GetWorld())
    {
        ToastExpireTime = W->GetTimeSeconds() + DurationSeconds;
    }
}

void ADevilApproachesHUD::SetFlowState(EHUDFlowState NewState)
{
    FlowState = NewState;
    if (FlowState == EHUDFlowState::IntroAnimatic)
    {
        IntroShotIndex = FMath::Clamp(IntroShotIndex, 0, 3);
    }
}

void ADevilApproachesHUD::SetIntroShotIndex(int32 NewShotIndex)
{
    IntroShotIndex = FMath::Clamp(NewShotIndex, 0, 3);
}

void ADevilApproachesHUD::AdvanceIntroShot()
{
    if (IntroShotIndex + 1 < 4)
    {
        ++IntroShotIndex;
    }
    else
    {
        IntroShotIndex = 0;
        FlowState = EHUDFlowState::Playing;
    }
}

void ADevilApproachesHUD::SetObjectiveText(const FString& InObjectiveText)
{
    ObjectiveText = InObjectiveText;
}

void ADevilApproachesHUD::ToggleCrewRoster()
{
    if (UGameInstance* GI = GetGameInstance())
    {
        if (UDungeonSimSubsystem* SimSub = GI->GetSubsystem<UDungeonSimSubsystem>())
        {
            SimSub->ToggleCrewRoster();
            bShowCrewRoster = SimSub->IsCrewRosterOpen();
            return;
        }
    }
    bShowCrewRoster = !bShowCrewRoster;
}

bool ADevilApproachesHUD::IsCrewRosterOpen() const
{
    if (UGameInstance* GI = GetGameInstance())
    {
        if (const UDungeonSimSubsystem* SimSub = GI->GetSubsystem<UDungeonSimSubsystem>())
        {
            return SimSub->IsCrewRosterOpen();
        }
    }
    return bShowCrewRoster;
}

void ADevilApproachesHUD::ToggleDebugQueueOverlay()
{
    if (UGameInstance* GI = GetGameInstance())
    {
        if (UDungeonSimSubsystem* SimSub = GI->GetSubsystem<UDungeonSimSubsystem>())
        {
            SimSub->ToggleDebugQueueOverlay();
            bShowDebugQueueOverlay = SimSub->IsDebugQueueOverlayOpen();
            return;
        }
    }
    bShowDebugQueueOverlay = !bShowDebugQueueOverlay;
}

bool ADevilApproachesHUD::IsDebugQueueOverlayOpen() const
{
    if (UGameInstance* GI = GetGameInstance())
    {
        if (const UDungeonSimSubsystem* SimSub = GI->GetSubsystem<UDungeonSimSubsystem>())
        {
            return SimSub->IsDebugQueueOverlayOpen();
        }
    }
    return bShowDebugQueueOverlay;
}

bool ADevilApproachesHUD::IsPointInHUDChrome(float ScreenX, float ScreenY) const
{
    if (FlowState != EHUDFlowState::Playing) return true;
    const UDungeonSimSubsystem* SimSub = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDungeonSimSubsystem>() : nullptr;
    if (RootWidget.IsValid())
    {
        return RootWidget->IsPointInHUDChrome(ScreenX, ScreenY, static_cast<uint8>(FlowState), SimSub);
    }
    return false;
}

FDevilHUDLayoutSnapshot ADevilApproachesHUD::GetHUDLayoutSnapshot() const
{
    const UDungeonSimSubsystem* SimSub = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDungeonSimSubsystem>() : nullptr;
    if (RootWidget.IsValid())
    {
        return RootWidget->BuildLayoutSnapshot(SimSub, SidebarReveal);
    }
    FDevilHUDLayoutSnapshot Empty;
    Empty.CrewCatalogCount = FDevilUnitCatalog::Get().Num();
    return Empty;
}

bool ADevilApproachesHUD::IsPointOverCrewScroll(float ScreenX, float ScreenY) const
{
    const UDungeonSimSubsystem* SimSub = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDungeonSimSubsystem>() : nullptr;
    if (RootWidget.IsValid())
    {
        return RootWidget->IsPointOverCrewScroll(ScreenX, ScreenY, SimSub, SidebarReveal);
    }
    return false;
}

void ADevilApproachesHUD::SetWorldGridDimensions(int32 Width, int32 Height, float TileCm)
{
    WorldGridWidth = FMath::Max(1, Width);
    WorldGridHeight = FMath::Max(1, Height);
    WorldTileCm = FMath::Max(10.0f, TileCm);
}

void ADevilApproachesHUD::SetMinimapPanHandler(TFunction<void(const FVector&)> Handler)
{
    MinimapPanHandler = MoveTemp(Handler);
}

void ADevilApproachesHUD::SetHireSpeciesHandler(TFunction<void(devil::core::SpeciesId)> Handler)
{
    HireSpeciesHandler = MoveTemp(Handler);
}

void ADevilApproachesHUD::PlayClickSfx() const
{
    if (UGameInstance* GI = GetGameInstance())
    {
        if (UDungeonAudioSubsystem* AudioSub = GI->GetSubsystem<UDungeonAudioSubsystem>())
        {
            AudioSub->PlaySfxCue(TEXT("SFX_UI_CLICK_01"));
        }
    }
}

void ADevilApproachesHUD::HandleSelectToolIndex(int32 ToolIndex)
{
    if (ADungeonPlayerController* PC = Cast<ADungeonPlayerController>(PlayerOwner))
    {
        const EBuildTool Clamped = static_cast<EBuildTool>(FMath::Clamp(ToolIndex, 0, 6));
        PC->SelectTool(Clamped);
    }
}

void ADevilApproachesHUD::InvokeHireSpecies(devil::core::SpeciesId Species)
{
    if (HireSpeciesHandler)
    {
        HireSpeciesHandler(Species);
        return;
    }

    // Safe fallback directly via UDungeonSimSubsystem when unbound
    UGameInstance* GI = GetGameInstance();
    UDungeonSimSubsystem* SimSub = GI ? GI->GetSubsystem<UDungeonSimSubsystem>() : nullptr;
    UDungeonAudioSubsystem* AudioSub = GI ? GI->GetSubsystem<UDungeonAudioSubsystem>() : nullptr;
    if (!SimSub || SimSub->IsOptionsOpen()) return;

    const FDevilUnitCatalogEntry* Entry = FDevilUnitCatalog::Get().FindBySpecies(Species);
    const int64 CostGold = Entry ? Entry->HireCostGold : 150;
    const FString Label = Entry ? Entry->DisplayName : FString(UTF8_TO_TCHAR(devil::core::RosterUtils::speciesDisplayName(Species)));

    const auto& Sim = SimSub->GetSim();
    if (!SimSub->CanQueueUnitSpawn(Species, CostGold))
    {
        if (AudioSub) AudioSub->PlaySfxCue(TEXT("SFX_ERROR_BUZZ_01"));
        if (Sim.activeCrewCount() + Sim.queuedSpawnCount() >= Sim.maxCrewCapacity())
        {
            ShowToast(FString::Printf(TEXT("Supply cap reached (%d/%d)!"), Sim.activeCrewCount(), Sim.maxCrewCapacity()));
        }
        else if (Sim.economy().getBalance(devil::core::ResourceType::Food) <
                 devil::core::CampaignSim::minFoodReserveForSpawn(Species))
        {
            const int64 MinFood = devil::core::CampaignSim::minFoodReserveForSpawn(Species) / devil::core::kMilliScale;
            ShowToast(FString::Printf(TEXT("Food reserve too low for %s (need %lld)!"), *Label, MinFood));
        }
        else
        {
            ShowToast(FString::Printf(TEXT("Not enough Gold to hire %s (%lldG)"), *Label, CostGold));
        }
        return;
    }

    const uint64 QueueId = SimSub->EnqueueUnitSpawn(Species, CostGold);
    if (QueueId == 0)
    {
        if (AudioSub) AudioSub->PlaySfxCue(TEXT("SFX_ERROR_BUZZ_01"));
        ShowToast(FString::Printf(TEXT("Unable to queue %s"), *Label));
        return;
    }
    if (AudioSub) AudioSub->PlaySfxCue(TEXT("SFX_COIN_DEPOSIT_01"));
    ShowToast(FString::Printf(TEXT("Queued %s (#%llu, -%lldG)"), *Label, static_cast<unsigned long long>(QueueId), CostGold));
}

void ADevilApproachesHUD::InvokeMinimapPan(const FVector& WorldPos)
{
    if (MinimapPanHandler)
    {
        MinimapPanHandler(WorldPos);
    }
}

void ADevilApproachesHUD::HandleToggleRosterFromUI()
{
    if (UGameInstance* GI = GetGameInstance())
    {
        if (UDungeonSimSubsystem* SimSub = GI->GetSubsystem<UDungeonSimSubsystem>())
        {
            SimSub->SetMenuBarOpen(false);
        }
    }
    if (ADungeonPlayerController* PC = Cast<ADungeonPlayerController>(PlayerOwner))
    {
        PC->ToggleCrewRoster();
    }
    else
    {
        ToggleCrewRoster();
        PlayClickSfx();
    }
}

void ADevilApproachesHUD::HandleToggleSidebarFromUI()
{
    if (UGameInstance* GI = GetGameInstance())
    {
        if (UDungeonSimSubsystem* SimSub = GI->GetSubsystem<UDungeonSimSubsystem>())
        {
            SimSub->ToggleSidebarCollapsed();
            PlayClickSfx();
        }
    }
}

void ADevilApproachesHUD::HandleToggleMenuFromUI()
{
    if (UGameInstance* GI = GetGameInstance())
    {
        if (UDungeonSimSubsystem* SimSub = GI->GetSubsystem<UDungeonSimSubsystem>())
        {
            SimSub->ToggleMenuBar();
            PlayClickSfx();
        }
    }
}

void ADevilApproachesHUD::HandleOpenOptionsFromUI()
{
    if (UGameInstance* GI = GetGameInstance())
    {
        if (UDungeonSimSubsystem* SimSub = GI->GetSubsystem<UDungeonSimSubsystem>())
        {
            SimSub->SetOptionsOpen(true);
            SimSub->SetMenuBarOpen(false);
            PlayClickSfx();
        }
    }
}

void ADevilApproachesHUD::HandleCloseOptionsFromUI()
{
    if (UGameInstance* GI = GetGameInstance())
    {
        if (UDungeonSimSubsystem* SimSub = GI->GetSubsystem<UDungeonSimSubsystem>())
        {
            SimSub->SetOptionsOpen(false);
            PlayClickSfx();
        }
    }
}

void ADevilApproachesHUD::HandleToggleBloodFromUI()
{
    if (UGameInstance* GI = GetGameInstance())
    {
        if (UDungeonSimSubsystem* SimSub = GI->GetSubsystem<UDungeonSimSubsystem>())
        {
            const bool bNow = SimSub->ToggleBloodDrips();
            PlayClickSfx();
            ShowToast(bNow ? TEXT("Blood Drips: ON") : TEXT("Blood Drips: OFF"));
        }
    }
}

void ADevilApproachesHUD::HandleSelectResumeSpeedFromUI(int32 Speed)
{
    if (UGameInstance* GI = GetGameInstance())
    {
        if (UDungeonSimSubsystem* SimSub = GI->GetSubsystem<UDungeonSimSubsystem>())
        {
            SimSub->SetResumeSpeedMultiplier(Speed);
            PlayClickSfx();
        }
    }
}

void ADevilApproachesHUD::HandleAdjustVolumeFromUI(float Delta)
{
    if (UGameInstance* GI = GetGameInstance())
    {
        if (UDungeonSimSubsystem* SimSub = GI->GetSubsystem<UDungeonSimSubsystem>())
        {
            const float Cur = SimSub->IsMasterMuted() ? 0.0f : SimSub->GetMasterVolume01();
            SimSub->SetMasterVolume01(Cur + Delta);
            PlayClickSfx();
        }
    }
}

void ADevilApproachesHUD::HandleToggleMuteFromUI()
{
    if (UGameInstance* GI = GetGameInstance())
    {
        if (UDungeonSimSubsystem* SimSub = GI->GetSubsystem<UDungeonSimSubsystem>())
        {
            SimSub->ToggleMasterMute();
            PlayClickSfx();
        }
    }
}

void ADevilApproachesHUD::HandleToggleDebugFromUI()
{
    if (UGameInstance* GI = GetGameInstance())
    {
        if (UDungeonSimSubsystem* SimSub = GI->GetSubsystem<UDungeonSimSubsystem>())
        {
            SimSub->ToggleDebugPanel();
            SimSub->SetMenuBarOpen(false);
            PlayClickSfx();
        }
    }
}

void ADevilApproachesHUD::HandleCloseDebugFromUI()
{
    if (UGameInstance* GI = GetGameInstance())
    {
        if (UDungeonSimSubsystem* SimSub = GI->GetSubsystem<UDungeonSimSubsystem>())
        {
            SimSub->SetDebugPanelOpen(false);
            PlayClickSfx();
        }
    }
}

void ADevilApproachesHUD::HandleRunDebugCommandFromUI()
{
    if (UGameInstance* GI = GetGameInstance())
    {
        UDungeonSimSubsystem* SimSub = GI->GetSubsystem<UDungeonSimSubsystem>();
        UDebugRuntimeApiSubsystem* ApiSub = GI->GetSubsystem<UDebugRuntimeApiSubsystem>();
        if (SimSub && ApiSub)
        {
            const FString Cmd = SimSub->GetDebugInputBuffer();
            SimSub->ClearDebugInput();
            if (!Cmd.TrimStartAndEnd().IsEmpty())
            {
                FString Out;
                ApiSub->ExecuteCommand(Cmd, Out);
            }
            PlayClickSfx();
        }
    }
}

void ADevilApproachesHUD::HandleFocusDebugInputFromUI()
{
    if (UGameInstance* GI = GetGameInstance())
    {
        if (UDungeonSimSubsystem* SimSub = GI->GetSubsystem<UDungeonSimSubsystem>())
        {
            SimSub->SetDebugInputFocused(true);
            PlayClickSfx();
        }
    }
}

void ADevilApproachesHUD::HandleSessionAction(int32 ActionIndex)
{
    if (UGameInstance* GI = GetGameInstance())
    {
        if (UDungeonSimSubsystem* SimSub = GI->GetSubsystem<UDungeonSimSubsystem>())
        {
            SimSub->SetMenuBarOpen(false);
        }
    }

    ADungeonPlayerController* PC = Cast<ADungeonPlayerController>(PlayerOwner);
    if (!PC) return;

    switch (ActionIndex)
    {
        case 0: PC->TriggerTestRaid(); break;
        case 1: PC->TogglePause(); break;
        case 2: PC->QuickSave(); break;
        case 3: PC->QuickLoad(); break;
        default: break;
    }
}

void ADevilApproachesHUD::HandleGlossarySelectRoom(devil::core::RoomType RoomType)
{
    EBuildTool Tool = EBuildTool::DigClaim;
    switch (RoomType)
    {
        case devil::core::RoomType::Treasury:        Tool = EBuildTool::Treasury; break;
        case devil::core::RoomType::Lair:            Tool = EBuildTool::Lair; break;
        case devil::core::RoomType::AnimalPen:       Tool = EBuildTool::AnimalPen; break;
        case devil::core::RoomType::TrainingChamber: Tool = EBuildTool::TrainingChamber; break;
        case devil::core::RoomType::Archive:         Tool = EBuildTool::Archive; break;
        case devil::core::RoomType::Stockpile:       Tool = EBuildTool::Stockpile; break;
        default: return;
    }

    if (UGameInstance* GI = GetGameInstance())
    {
        if (UDungeonSimSubsystem* SimSub = GI->GetSubsystem<UDungeonSimSubsystem>())
        {
            SimSub->SetCrewRosterOpen(false);
        }
    }
    bShowCrewRoster = false;

    if (ADungeonPlayerController* PC = Cast<ADungeonPlayerController>(PlayerOwner))
    {
        PC->SelectTool(Tool);
    }
}

bool ADevilApproachesHUD::TriggerMainMenuAction(bool bContinue)
{
    if (!RootWidget.IsValid()) return false;
    return RootWidget->TriggerMainMenuAction(bContinue);
}

void ADevilApproachesHUD::OpenGalleryFromDebug(int32 TabIdx, int32 ItemIdx)
{
    if (RootWidget.IsValid())
    {
        RootWidget->OpenGalleryModal(TabIdx, ItemIdx);
    }
}

void ADevilApproachesHUD::CloseGalleryFromDebug()
{
    if (RootWidget.IsValid())
    {
        RootWidget->CloseGalleryModal();
    }
}
