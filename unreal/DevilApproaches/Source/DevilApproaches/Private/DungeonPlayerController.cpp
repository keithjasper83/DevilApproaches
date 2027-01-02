#include "DungeonPlayerController.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "CharacterFeedbackComponent.h"
#include "ChunkVisualBuilder.h"
#include "DebugRuntimeApiSubsystem.h"
#include "DevilApproachesGameMode.h"
#include "DevilApproachesHUD.h"
#include "DungeonAudioSubsystem.h"
#include "DungeonSimSubsystem.h"
#include "UI/DevilUnitCatalog.h"
#include "Core/RosterUtils.hpp"
#include "Animation/AnimSequence.h"
#include "Animation/SkeletalMeshActor.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/GameInstance.h"
#include "Engine/PointLight.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/SpotLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "InputCoreTypes.h"
#include "InputKeyEventArgs.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
    constexpr float kForwardYawOffsetDeg = -90.0f;
    constexpr int32 kMaxDragSpan = 16;

    const TCHAR* UnitCharacterFolder(devil::core::SpeciesId Species)
    {
        switch (Species)
        {
            case devil::core::SpeciesId::Delver:          return TEXT("CREW_01_DELVER");
            case devil::core::SpeciesId::IroncladBrute:   return TEXT("CREW_02_IRONCLAD");
            case devil::core::SpeciesId::VeinStalker:     return TEXT("CREW_03_VEIN_STALKER");
            case devil::core::SpeciesId::GlyphScribe:     return TEXT("CREW_04_GLYPH_SCRIBE");
            case devil::core::SpeciesId::CinderArbalest:  return TEXT("CREW_05_CINDER_ARBALEST");
            case devil::core::SpeciesId::AshMarshal:      return TEXT("CREW_06_ASH_MARSHAL");
            case devil::core::SpeciesId::DeepSapper:      return TEXT("CREW_07_DEEP_SAPPER");
            case devil::core::SpeciesId::Runesmith:       return TEXT("CREW_08_RUNESMITH");
            case devil::core::SpeciesId::BlightAlchemist: return TEXT("CREW_09_BLIGHT_ALCHEMIST");
            case devil::core::SpeciesId::CryptWarden:     return TEXT("CREW_10_CRYPT_WARDEN");
            case devil::core::SpeciesId::HoundMaster:     return TEXT("CREW_11_HOUND_MASTER");
            case devil::core::SpeciesId::VeilWeaver:      return TEXT("CREW_12_VEIL_WEAVER");
            case devil::core::SpeciesId::IronPionier:     return TEXT("CREW_13_IRON_PIONIER");
            case devil::core::SpeciesId::OmenSeer:        return TEXT("CREW_14_OMEN_SEER");
            case devil::core::SpeciesId::PyreExecutioner: return TEXT("CREW_15_PYRE_EXECUTIONER");
            default:                                      return TEXT("CREW_01_DELVER");
        }
    }

    const TCHAR* EnemyCharacterFolder(devil::core::HostileRole Role)
    {
        switch (Role)
        {
            case devil::core::HostileRole::Tank:        return TEXT("ENEMY_TANK");
            case devil::core::HostileRole::Archer:      return TEXT("ENEMY_ARCHER");
            case devil::core::HostileRole::Spellcaster: return TEXT("ENEMY_SPELLCASTER");
            case devil::core::HostileRole::Soldier:
            default:                                    return TEXT("ENEMY_SOLDIER");
        }
    }

    const TCHAR* BossCharacterFolder(int32 MissionNumber)
    {
        switch (MissionNumber)
        {
            case 10:  return TEXT("BOSS_10_BELLBACK");
            case 20:  return TEXT("BOSS_20_ROOT_WIDOW");
            case 30:  return TEXT("BOSS_30_CINDER_GRAZER");
            case 40:  return TEXT("BOSS_40_CHOIR_OF_TEETH");
            case 50:  return TEXT("BOSS_50_SALT_REGENT");
            case 60:  return TEXT("BOSS_60_LANTERN_MAW");
            case 70:  return TEXT("BOSS_70_OSSUARY_ENGINE");
            case 80:  return TEXT("BOSS_80_CROWN_OF_MOTHS");
            case 90:  return TEXT("BOSS_90_UNDERTOW_SAINT");
            case 100: return TEXT("BOSS_100_HOLLOW_SOVEREIGN");
            default:  return TEXT("DEVIL_OVERLORD");
        }
    }

    USkeletalMesh* LoadCastSkeletalMesh(const TCHAR* Id)
    {
        const FString Path = FString::Printf(TEXT("/Game/DevilApproaches/Characters/%s/%s.%s"), Id, Id, Id);
        if (USkeletalMesh* Mesh = LoadObject<USkeletalMesh>(nullptr, *Path))
        {
            return Mesh;
        }
        return LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/DevilApproaches/Characters/CHR_C04_OVERSEER_MASTER/CHR_C04_OVERSEER_MASTER.CHR_C04_OVERSEER_MASTER"));
    }

    UAnimSequence* LoadCastAnim(const TCHAR* Id, EUnitAnimState State)
    {
        const TCHAR* AnimSuffix = TEXT("Idle");
        switch (State)
        {
            case EUnitAnimState::Walk:      AnimSuffix = TEXT("Walk"); break;
            case EUnitAnimState::Dig:       AnimSuffix = TEXT("Dig"); break;
            case EUnitAnimState::Celebrate: AnimSuffix = TEXT("Celebrate"); break;
            case EUnitAnimState::Attack:    AnimSuffix = TEXT("Attack"); break;
            case EUnitAnimState::Idle:
            default:                        AnimSuffix = TEXT("Idle"); break;
        }

        const FString Candidates[] = {
            FString::Printf(TEXT("%s_Anim_%s_Armature_%s"), Id, Id, AnimSuffix),
            FString::Printf(TEXT("%s%s_Armature_%s"), Id, Id, AnimSuffix),
            FString::Printf(TEXT("%s_Anim_%s"), Id, AnimSuffix),
            FString::Printf(TEXT("%s_%s"), Id, AnimSuffix),
        };
        for (const FString& AssetName : Candidates)
        {
            const FString Path = FString::Printf(TEXT("/Game/DevilApproaches/Characters/%s/%s.%s"), Id, *AssetName, *AssetName);
            if (UAnimSequence* Seq = LoadObject<UAnimSequence>(nullptr, *Path))
            {
                return Seq;
            }
        }
        return nullptr;
    }

    USkeletalMesh* LoadUnitSkeletalMesh(devil::core::SpeciesId Species)
    {
        return LoadCastSkeletalMesh(UnitCharacterFolder(Species));
    }

    UAnimSequence* LoadUnitAnim(devil::core::SpeciesId Species, EUnitAnimState State)
    {
        return LoadCastAnim(UnitCharacterFolder(Species), State);
    }

    float SpeciesMoveSpeedCmPerSec(devil::core::SpeciesId Species, bool bWorking)
    {
        if (const FDevilUnitCatalogEntry* Entry = FDevilUnitCatalog::Get().FindBySpecies(Species))
        {
            return bWorking ? Entry->MoveSpeedWorkingCm : Entry->MoveSpeedIdleCm;
        }
        return bWorking ? 190.0f : 100.0f;
    }

    const TCHAR* MaterialLabel(devil::core::Material M)
    {
        switch (M)
        {
            case devil::core::Material::Bedrock:      return TEXT("Bedrock (Unbreakable)");
            case devil::core::Material::SolidRock:    return TEXT("Solid Rock (Unbreakable)");
            case devil::core::Material::Dirt:         return TEXT("Dirt");
            case devil::core::Material::OreVein:      return TEXT("Ore Vein");
            case devil::core::Material::GoldSeam:     return TEXT("Gold Seam");
            case devil::core::Material::FungalGround: return TEXT("Fungal");
            case devil::core::Material::WaterSeep:    return TEXT("Water");
            case devil::core::Material::Empty:        return TEXT("Floor");
            case devil::core::Material::Rubble:       return TEXT("Rubble");
            case devil::core::Material::Lava:         return TEXT("Lava");
            case devil::core::Material::Breach:       return TEXT("Breach");
            default:                                  return TEXT("Hazard");
        }
    }

    const TCHAR* RoomLabel(devil::core::RoomType R)
    {
        switch (R)
        {
            case devil::core::RoomType::DungeonHeart:    return TEXT("Heart");
            case devil::core::RoomType::Treasury:        return TEXT("Treasury");
            case devil::core::RoomType::Stockpile:       return TEXT("Stockpile");
            case devil::core::RoomType::Lair:            return TEXT("Lair");
            case devil::core::RoomType::AnimalPen:       return TEXT("AnimalPen");
            case devil::core::RoomType::TrainingChamber: return TEXT("Training");
            case devil::core::RoomType::Archive:         return TEXT("Archive");
            default:                                     return TEXT("None");
        }
    }

    const TCHAR* UnitArchetypeId(devil::core::SpeciesId Species)
    {
        switch (Species)
        {
            case devil::core::SpeciesId::IroncladBrute:
            case devil::core::SpeciesId::Runesmith:
            case devil::core::SpeciesId::CryptWarden:
                return TEXT("C02");

            case devil::core::SpeciesId::GlyphScribe:
            case devil::core::SpeciesId::BlightAlchemist:
            case devil::core::SpeciesId::VeilWeaver:
            case devil::core::SpeciesId::OmenSeer:
                return TEXT("C03");

            case devil::core::SpeciesId::CinderArbalest:
            case devil::core::SpeciesId::AshMarshal:
            case devil::core::SpeciesId::PyreExecutioner:
                return TEXT("C05");

            case devil::core::SpeciesId::Delver:
            case devil::core::SpeciesId::VeinStalker:
            case devil::core::SpeciesId::DeepSapper:
            case devil::core::SpeciesId::HoundMaster:
            case devil::core::SpeciesId::IronPionier:
            default:
                return TEXT("C04");
        }
    }

    FString QuickSavePath()
    {
        return FPaths::ProjectSavedDir() / TEXT("DevilApproaches_QuickSave.bin");
    }

    bool TryMapKeyToAscii(const FKey& Key, bool bShift, TCHAR& OutChar)
    {
        if (Key == EKeys::SpaceBar) { OutChar = TEXT(' '); return true; }
        if (Key == EKeys::Hyphen || Key == EKeys::Subtract) { OutChar = bShift ? TEXT('_') : TEXT('-'); return true; }
        if (Key == EKeys::Underscore) { OutChar = TEXT('_'); return true; }
        if (Key == EKeys::Period || Key == EKeys::Decimal) { OutChar = TEXT('.'); return true; }
        if (Key == EKeys::Slash || Key == EKeys::Divide) { OutChar = TEXT('/'); return true; }
        if (Key == EKeys::Equals) { OutChar = bShift ? TEXT('+') : TEXT('='); return true; }
        if (Key == EKeys::Comma) { OutChar = TEXT(','); return true; }
        if (Key == EKeys::Semicolon) { OutChar = bShift ? TEXT(':') : TEXT(';'); return true; }

        if (Key == EKeys::Zero || Key == EKeys::NumPadZero)   { OutChar = TEXT('0'); return true; }
        if (Key == EKeys::One || Key == EKeys::NumPadOne)     { OutChar = TEXT('1'); return true; }
        if (Key == EKeys::Two || Key == EKeys::NumPadTwo)     { OutChar = TEXT('2'); return true; }
        if (Key == EKeys::Three || Key == EKeys::NumPadThree) { OutChar = TEXT('3'); return true; }
        if (Key == EKeys::Four || Key == EKeys::NumPadFour)   { OutChar = TEXT('4'); return true; }
        if (Key == EKeys::Five || Key == EKeys::NumPadFive)   { OutChar = TEXT('5'); return true; }
        if (Key == EKeys::Six || Key == EKeys::NumPadSix)     { OutChar = TEXT('6'); return true; }
        if (Key == EKeys::Seven || Key == EKeys::NumPadSeven) { OutChar = TEXT('7'); return true; }
        if (Key == EKeys::Eight || Key == EKeys::NumPadEight) { OutChar = TEXT('8'); return true; }
        if (Key == EKeys::Nine || Key == EKeys::NumPadNine)   { OutChar = TEXT('9'); return true; }

        static const FKey LetterKeys[] = {
            EKeys::A, EKeys::B, EKeys::C, EKeys::D, EKeys::E, EKeys::F, EKeys::G,
            EKeys::H, EKeys::I, EKeys::J, EKeys::K, EKeys::L, EKeys::M, EKeys::N,
            EKeys::O, EKeys::P, EKeys::Q, EKeys::R, EKeys::S, EKeys::T, EKeys::U,
            EKeys::V, EKeys::W, EKeys::X, EKeys::Y, EKeys::Z
        };
        for (int32 i = 0; i < UE_ARRAY_COUNT(LetterKeys); ++i)
        {
            if (Key == LetterKeys[i])
            {
                OutChar = static_cast<TCHAR>((bShift ? TEXT('A') : TEXT('a')) + i);
                return true;
            }
        }
        return false;
    }

    void CountCompletedJobsByKind(const devil::core::JobScheduler& Sched, size_t& OutDig, size_t& OutClaim, size_t& OutFortify, size_t& OutDeposit)
    {
        OutDig = 0;
        OutClaim = 0;
        OutFortify = 0;
        OutDeposit = 0;
        for (const auto& [Jid, Job] : Sched.allJobs())
        {
            (void)Jid;
            if (Job.state != devil::core::JobState::Completed) continue;
            if (Job.kind == devil::core::JobKind::Dig) ++OutDig;
            else if (Job.kind == devil::core::JobKind::Claim) ++OutClaim;
            else if (Job.kind == devil::core::JobKind::Fortify) ++OutFortify;
            else if (Job.kind == devil::core::JobKind::Deposit) ++OutDeposit;
        }
    }
}

ADungeonPlayerController::ADungeonPlayerController()
{
    bShowMouseCursor = true;
    bEnableClickEvents = true;
    bEnableMouseOverEvents = true;
    TargetCameraDistance = CameraDistance;
}

void ADungeonPlayerController::BeginPlay()
{
    Super::BeginPlay();
    RestoreStrategyInput();
    BindHUDCallbacks();
}

void ADungeonPlayerController::RestoreStrategyInput()
{
    bShowMouseCursor = true;
    FInputModeGameAndUI InputMode;
    InputMode.SetHideCursorDuringCapture(false);
    InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
    SetInputMode(InputMode);
}

void ADungeonPlayerController::SetStrategyCamera(ACameraActor* InCam, const FVector& InFocusPoint)
{
    StrategyCam = InCam;
    SetCameraFocusPoint(InFocusPoint);
    if (StrategyCam)
    {
        SetViewTarget(StrategyCam);
        UpdateCameraTransform();
    }
}

void ADungeonPlayerController::SetCameraFocusPoint(const FVector& NewFocusPoint)
{
    float MaxX = 12800.0f;
    float MaxY = 12800.0f;
    if (UDungeonSimSubsystem* SimSub = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDungeonSimSubsystem>() : nullptr)
    {
        const auto& Grid = SimSub->GetSim().grid();
        const float TileCm = FMath::Max(10.0f, static_cast<float>(Grid.tileSizeCm()));
        MaxX = FMath::Max(TileCm, static_cast<float>(Grid.width()) * TileCm);
        MaxY = FMath::Max(TileCm, static_cast<float>(Grid.height()) * TileCm);
    }
    FocusPoint.X = FMath::Clamp(NewFocusPoint.X, 0.0f, MaxX);
    FocusPoint.Y = FMath::Clamp(NewFocusPoint.Y, 0.0f, MaxY);
    UpdateCameraTransform();
}

void ADungeonPlayerController::SetChunkBuilder(AChunkVisualBuilder* InBuilder)
{
    ChunkBuilder = InBuilder;
    BindHUDCallbacks();
}

void ADungeonPlayerController::BindHUDCallbacks()
{
    ADevilApproachesHUD* H = Cast<ADevilApproachesHUD>(GetHUD());
    if (!H) return;

    if (UDungeonSimSubsystem* SimSub = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDungeonSimSubsystem>() : nullptr)
    {
        const auto& Grid = SimSub->GetSim().grid();
        H->SetWorldGridDimensions(Grid.width(), Grid.height(), static_cast<float>(Grid.tileSizeCm()));
    }

    if (BoundHUD.Get() != H)
    {
        BoundHUD = H;
        TWeakObjectPtr<ADungeonPlayerController> WeakSelf(this);
        H->SetMinimapPanHandler([WeakSelf](const FVector& WorldPos)
        {
            if (ADungeonPlayerController* Self = WeakSelf.Get())
            {
                Self->SetCameraFocusPoint(WorldPos);
            }
        });
        H->SetHireSpeciesHandler([WeakSelf](devil::core::SpeciesId Species)
        {
            if (ADungeonPlayerController* Self = WeakSelf.Get())
            {
                Self->HireSpecies(Species);
            }
        });
    }
}

void ADungeonPlayerController::SetupInputComponent()
{
    Super::SetupInputComponent();
    if (!InputComponent) return;

    InputComponent->BindKey(EKeys::LeftMouseButton, IE_Pressed,  this, &ADungeonPlayerController::HandleLeftPress);
    InputComponent->BindKey(EKeys::LeftMouseButton, IE_Released, this, &ADungeonPlayerController::HandleLeftRelease);
    InputComponent->BindKey(EKeys::RightMouseButton, IE_Pressed, this, &ADungeonPlayerController::HandleRightPress);
    InputComponent->BindKey(EKeys::SpaceBar,        IE_Pressed,  this, &ADungeonPlayerController::TogglePause);
    InputComponent->BindKey(EKeys::F5,              IE_Pressed,  this, &ADungeonPlayerController::QuickSave);
    InputComponent->BindAxisKey(EKeys::MouseWheelAxis, this, &ADungeonPlayerController::HandleMouseWheelAxis);
    InputComponent->BindKey(EKeys::F9,              IE_Pressed,  this, &ADungeonPlayerController::QuickLoad);
}

bool ADungeonPlayerController::InputKey(const FInputKeyEventArgs& Params)
{
    UDungeonSimSubsystem* SimSub = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDungeonSimSubsystem>() : nullptr;
    if (SimSub && SimSub->IsDebugInputFocused())
    {
        if (Params.Event == IE_Pressed || Params.Event == IE_Repeat)
        {
            if (Params.Key == EKeys::F12)
            {
                SimSub->ToggleDebugPanel();
                return true;
            }
            if (Params.Key == EKeys::Escape)
            {
                SimSub->SetDebugInputFocused(false);
                return true;
            }
            if (Params.Key == EKeys::BackSpace)
            {
                SimSub->BackspaceDebugInput();
                return true;
            }
            if (Params.Key == EKeys::Up)
            {
                SimSub->HistoryStepDebugInput(-1);
                return true;
            }
            if (Params.Key == EKeys::Down)
            {
                SimSub->HistoryStepDebugInput(1);
                return true;
            }
            if (Params.Key == EKeys::Enter)
            {
                const FString Cmd = SimSub->GetDebugInputBuffer();
                SimSub->ClearDebugInput();
                if (!Cmd.TrimStartAndEnd().IsEmpty())
                {
                    if (UDebugRuntimeApiSubsystem* ApiSub = GetGameInstance()->GetSubsystem<UDebugRuntimeApiSubsystem>())
                    {
                        FString DummyResult;
                        ApiSub->ExecuteCommand(Cmd, DummyResult);
                    }
                }
                return true;
            }

            const bool bShift = IsInputKeyDown(EKeys::LeftShift) || IsInputKeyDown(EKeys::RightShift);
            TCHAR Ch = 0;
            if (TryMapKeyToAscii(Params.Key, bShift, Ch))
            {
                SimSub->AppendDebugInputChar(Ch);
                return true;
            }
        }

        // Consume non-mouse keys while typing in debug console so hotkeys do not fire
        if (!Params.Key.IsMouseButton())
        {
            return true;
        }
    }

    return Super::InputKey(Params);
}

FString ADungeonPlayerController::GetActiveToolName() const
{
    switch (ActiveTool)
    {
        case EBuildTool::DigClaim:        return TEXT("1 · Dig / Claim");
        case EBuildTool::Treasury:        return TEXT("2 · Treasury (50G, 20S)");
        case EBuildTool::Lair:            return TEXT("3 · Lair (40G, 20S)");
        case EBuildTool::AnimalPen:       return TEXT("4 · Animal Pen (60G, 25S)");
        case EBuildTool::TrainingChamber: return TEXT("5 · Training (80G, 30S)");
        case EBuildTool::Archive:         return TEXT("6 · Archive (100G, 35S)");
        case EBuildTool::Workshop:        return TEXT("7 · Workshop (90G, 30S)");
        case EBuildTool::Door:            return TEXT("8 · Door Lv.1 (100G, 40O)");
        case EBuildTool::Trap:            return TEXT("9 · Spike Trap (80G, 30O)");
        case EBuildTool::Stockpile:       return TEXT("7 · Stockpile (45G, 15S)");
        default:                          return TEXT("Dig / Claim");
    }
}

void ADungeonPlayerController::HandleMouseWheelAxis(float Value)
{
    if (IsInCreatureView() || FMath::IsNearlyZero(Value))
    {
        return;
    }

    float MouseX = 0.0f, MouseY = 0.0f;
    if (GetMousePosition(MouseX, MouseY))
    {
        if (ADevilApproachesHUD* H = Cast<ADevilApproachesHUD>(GetHUD()))
        {
            if (H->IsPointOverCrewScroll(MouseX, MouseY))
            {
                return;
            }
        }
    }

    TargetCameraDistance = FMath::Clamp(TargetCameraDistance - Value * 400.0f, 1000.0f, 9000.0f);
}

void ADungeonPlayerController::GetDragRect(devil::core::TileCoord& OutMin, devil::core::TileCoord& OutMax) const
{
    int32 MinX = FMath::Min(DragStartTile.x, DragCurrentTile.x);
    int32 MaxX = FMath::Max(DragStartTile.x, DragCurrentTile.x);
    int32 MinY = FMath::Min(DragStartTile.y, DragCurrentTile.y);
    int32 MaxY = FMath::Max(DragStartTile.y, DragCurrentTile.y);

    if (MaxX - MinX + 1 > kMaxDragSpan)
    {
        if (DragCurrentTile.x >= DragStartTile.x) MaxX = MinX + kMaxDragSpan - 1;
        else MinX = MaxX - kMaxDragSpan + 1;
    }
    if (MaxY - MinY + 1 > kMaxDragSpan)
    {
        if (DragCurrentTile.y >= DragStartTile.y) MaxY = MinY + kMaxDragSpan - 1;
        else MinY = MaxY - kMaxDragSpan + 1;
    }

    OutMin = { MinX, MinY };
    OutMax = { MaxX, MaxY };
}

void ADungeonPlayerController::PlaySfx(const FString& CueId)
{
    if (UGameInstance* GI = GetGameInstance())
    {
        if (UDungeonAudioSubsystem* AudioSub = GI->GetSubsystem<UDungeonAudioSubsystem>())
        {
            AudioSub->PlaySfxCue(CueId);
        }
    }
}

void ADungeonPlayerController::PlaySfxVaried(const FString& BasePrefix, int32 VariantCount, float PitchMin, float PitchMax)
{
    if (UGameInstance* GI = GetGameInstance())
    {
        if (UDungeonAudioSubsystem* AudioSub = GI->GetSubsystem<UDungeonAudioSubsystem>())
        {
            AudioSub->PlaySfxCueVaried(BasePrefix, VariantCount, PitchMin, PitchMax, 1.0f);
        }
    }
}

void ADungeonPlayerController::PlayCharacterSfx(const FString& CharacterFolder)
{
    if (UGameInstance* GI = GetGameInstance())
    {
        if (UDungeonAudioSubsystem* AudioSub = GI->GetSubsystem<UDungeonAudioSubsystem>())
        {
            AudioSub->PlayCharacterClickSfx(CharacterFolder);
        }
    }
}

void ADungeonPlayerController::SelectTool(EBuildTool Tool)
{
    UDungeonSimSubsystem* SimSub = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDungeonSimSubsystem>() : nullptr;
    if (SimSub && (SimSub->IsDebugInputFocused() || SimSub->IsOptionsOpen())) return;

    ActiveTool = Tool;
    bIsDragSelecting = false;
    ClearSelectedRoom();
    if (ChunkBuilder) ChunkBuilder->UpdateDragSelectionPreview(false, {0, 0}, {0, 0}, 200.0f, false);
    PlaySfx(TEXT("SFX_UI_CLICK_01"));
    Toast(FString::Printf(TEXT("Tool: %s"), *GetActiveToolName()));
}

void ADungeonPlayerController::HireSpecies(devil::core::SpeciesId Species)
{
    const FDevilUnitCatalogEntry* Entry = FDevilUnitCatalog::Get().FindBySpecies(Species);
    const int64 CostGold = Entry ? Entry->HireCostGold : 150;
    const FString Label = Entry
        ? Entry->DisplayName
        : FString(UTF8_TO_TCHAR(devil::core::RosterUtils::speciesDisplayName(Species)));
    HireCreature(Species, CostGold, Label);
}

void ADungeonPlayerController::HireDelver()
{
    HireSpecies(devil::core::SpeciesId::Delver);
}

void ADungeonPlayerController::HireBrute()
{
    HireSpecies(devil::core::SpeciesId::IroncladBrute);
}

void ADungeonPlayerController::ToggleCrewRoster()
{
    UDungeonSimSubsystem* SimSub = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDungeonSimSubsystem>() : nullptr;
    if (SimSub && SimSub->IsDebugInputFocused()) return;

    PlaySfx(TEXT("SFX_UI_CLICK_01"));
    if (SimSub)
    {
        SimSub->ToggleCrewRoster();
        if (ADevilApproachesHUD* H = Cast<ADevilApproachesHUD>(GetHUD()))
        {
            if (H->IsCrewRosterOpen() != SimSub->IsCrewRosterOpen())
            {
                H->ToggleCrewRoster();
            }
        }
    }
    else if (ADevilApproachesHUD* H = Cast<ADevilApproachesHUD>(GetHUD()))
    {
        H->ToggleCrewRoster();
    }
}

void ADungeonPlayerController::ToggleDebugQueueOverlay()
{
    UDungeonSimSubsystem* SimSub = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDungeonSimSubsystem>() : nullptr;
    if (SimSub && SimSub->IsDebugInputFocused()) return;

    PlaySfx(TEXT("SFX_UI_CLICK_01"));
    bool bNowOpen = false;
    if (SimSub)
    {
        SimSub->ToggleDebugQueueOverlay();
        bNowOpen = SimSub->IsDebugQueueOverlayOpen();
    }
    if (ADevilApproachesHUD* H = Cast<ADevilApproachesHUD>(GetHUD()))
    {
        if (SimSub)
        {
            if (H->IsDebugQueueOverlayOpen() != bNowOpen)
            {
                H->ToggleDebugQueueOverlay();
            }
        }
        else
        {
            H->ToggleDebugQueueOverlay();
            bNowOpen = H->IsDebugQueueOverlayOpen();
        }
    }
    Toast(bNowOpen ? TEXT("Debug Queue Overlay: ON [G]") : TEXT("Debug Queue Overlay: OFF [G]"));
}

void ADungeonPlayerController::ClearSelectedRoom()
{
    SelectedRoomId = 0;
    if (ChunkBuilder)
    {
        UDungeonSimSubsystem* SimSub = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDungeonSimSubsystem>() : nullptr;
        const float TileCm = SimSub ? static_cast<float>(SimSub->GetSim().grid().tileSizeCm()) : 200.0f;
        ChunkBuilder->UpdateSelectedRoomHighlight({}, TileCm);
    }
}

void ADungeonPlayerController::ClearUnitActors()
{
    ExitCreatureView();
    SelectedCrewId = 0;
    for (auto& Pair : UnitActors)
    {
        if (Pair.Value && IsValid(Pair.Value))
        {
            Pair.Value->Destroy();
        }
    }
    UnitActors.Empty();
    UnitBaseZ.Empty();
    UnitAnimStates.Empty();
    UnitSpecies.Empty();
    UnitWanderTargets.Empty();
    UnitWanderWait.Empty();
    DelverLanternMeshes.Empty();
    DelverLanternLights.Empty();
    UnitCarryGoldMeshes.Empty();
    UnitEmergenceTimers.Empty();
    HoveredUnitId = 0;
}

void ADungeonPlayerController::SyncDelverLanternVisibility(uint64 UnitId, bool bVisible)
{
    if (UStaticMeshComponent* LanternMesh = DelverLanternMeshes.FindRef(UnitId).Get())
    {
        LanternMesh->SetVisibility(bVisible);
    }
    if (UPointLightComponent* LanternLight = DelverLanternLights.FindRef(UnitId).Get())
    {
        LanternLight->SetVisibility(bVisible);
    }
}

void ADungeonPlayerController::TogglePause()
{
    UDungeonSimSubsystem* SimSub = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDungeonSimSubsystem>() : nullptr;
    if (!SimSub || SimSub->IsDebugInputFocused()) return;
    if (SimSub->IsPausedByOptions() || SimSub->IsOptionsOpen())
    {
        PlaySfx(TEXT("SFX_ERROR_BUZZ_01"));
        Toast(TEXT("Close Options to resume gameplay"));
        return;
    }

    auto& Sim = SimSub->GetSim();
    PlaySfx(TEXT("SFX_UI_CLICK_01"));
    if (Sim.speedMultiplier() == 0)
    {
        const int32 ResumeSpeed = FMath::Max(1, LastSavedSpeed);
        SimSub->SetSpeedMultiplier(ResumeSpeed);
        Toast(FString::Printf(TEXT("Resumed (%dx)"), Sim.speedMultiplier()));
    }
    else
    {
        LastSavedSpeed = Sim.speedMultiplier();
        SimSub->SetSpeedMultiplier(0);
        Toast(TEXT("Paused"));
    }
}

void ADungeonPlayerController::AdjustSpeed(bool bFaster)
{
    UDungeonSimSubsystem* SimSub = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDungeonSimSubsystem>() : nullptr;
    if (!SimSub || SimSub->IsDebugInputFocused()) return;
    if (SimSub->IsPausedByOptions() || SimSub->IsOptionsOpen())
    {
        PlaySfx(TEXT("SFX_ERROR_BUZZ_01"));
        Toast(TEXT("Close Options to resume gameplay"));
        return;
    }

    auto& Sim = SimSub->GetSim();
    const int32 Cur = Sim.speedMultiplier();
    int32 Next = Cur;
    if (bFaster) Next = (Cur <= 0) ? 1 : (Cur == 1 ? 2 : 4);
    else         Next = (Cur >= 4) ? 2 : (Cur == 2 ? 1 : 0);
    SimSub->SetSpeedMultiplier(Next);
    if (Next > 0) LastSavedSpeed = Next;
    PlaySfx(TEXT("SFX_UI_CLICK_01"));
    Toast(Next == 0 ? TEXT("Paused (0x)") : FString::Printf(TEXT("Speed: %dx"), Next));
}

void ADungeonPlayerController::HireCreature(devil::core::SpeciesId Species, int64 CostGold, const FString& Label)
{
    UDungeonSimSubsystem* SimSub = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDungeonSimSubsystem>() : nullptr;
    if (!SimSub || SimSub->IsDebugInputFocused() || SimSub->IsOptionsOpen()) return;
    const auto& Sim = SimSub->GetSim();
    if (!SimSub->CanQueueUnitSpawn(Species, CostGold))
    {
        PlaySfx(TEXT("SFX_ERROR_BUZZ_01"));
        if (Sim.activeCrewCount() + Sim.queuedSpawnCount() >= Sim.maxCrewCapacity())
        {
            Toast(FString::Printf(TEXT("Supply cap reached (%d/%d, %d queued)! Build an Animal Pen."),
                Sim.activeCrewCount(), Sim.maxCrewCapacity(), Sim.queuedSpawnCount()));
        }
        else if (Sim.economy().getBalance(devil::core::ResourceType::Food) <
                 devil::core::CampaignSim::minFoodReserveForSpawn(Species))
        {
            const int64 MinFood = devil::core::CampaignSim::minFoodReserveForSpawn(Species) / devil::core::kMilliScale;
            Toast(FString::Printf(TEXT("Food reserve too low to recruit %s (need %lld Food)!"), *Label, MinFood));
        }
        else
        {
            Toast(FString::Printf(TEXT("Not enough Gold to hire %s (%lldG)"), *Label, CostGold));
        }
        return;
    }

    const uint64 QueueId = SimSub->EnqueueUnitSpawn(Species, CostGold);
    if (QueueId == 0)
    {
        PlaySfx(TEXT("SFX_ERROR_BUZZ_01"));
        Toast(FString::Printf(TEXT("Unable to queue %s"), *Label));
        return;
    }
    const float SpawnDur = devil::core::RosterUtils::speciesSpawnDurationSec(Species);
    PlaySfx(TEXT("SFX_COIN_DEPOSIT_01"));
    Toast(FString::Printf(TEXT("Queued %s (#%llu, %.0fs at Heart, -%lldG)"),
        *Label, static_cast<unsigned long long>(QueueId), SpawnDur, CostGold));
}

void ADungeonPlayerController::TriggerTestRaid()
{
    UDungeonSimSubsystem* SimSub = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDungeonSimSubsystem>() : nullptr;
    if (!SimSub || SimSub->IsDebugInputFocused() || SimSub->IsOptionsOpen()) return;
    auto& Sim = SimSub->GetSim();
    Sim.spawnTestRaid();
    PlaySfx(TEXT("SFX_RAID_HORN_01"));
    BroadcastUnitMood(ECharacterMood::Warning, TEXT("Breach! Raiders approaching the Dungeon Heart!"));
    if (UDungeonAudioSubsystem* AudioSub = GetGameInstance()->GetSubsystem<UDungeonAudioSubsystem>())
    {
        AudioSub->TransitionToMusicState(EDungeonMusicState::Combat);
    }
    Toast(TEXT("Test raid spawned! Defend the Dungeon Heart!"));
}

void ADungeonPlayerController::RestartAfterOutcome()
{
    UDungeonSimSubsystem* SimSub = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDungeonSimSubsystem>() : nullptr;
    if (!SimSub || SimSub->IsDebugInputFocused()) return;
    SimSub->RestartCampaign();
    LastSyncedSimTimeSec = 0.0;
    LastCompletedJobsSeen = 0;
    LastDigCompletedSeen = 0;
    LastClaimCompletedSeen = 0;
    LastFortifyCompletedSeen = 0;
    LastDepositCompletedSeen = 0;
    LastFloorGoldTotal = 0;
    bFloorGoldBaselineSet = false;
    LastActiveJobCount = 0;
    LastGoldMilliSeen = SimSub->GetSim().economy().getBalance(devil::core::ResourceType::Gold);
    bGoldBaselineSet = true;
    LastOutcomeSeen = devil::core::CampaignOutcome::InProgress;
    bWasRaidActive = false;
    LastSavedSpeed = 1;
    bIsDragSelecting = false;
    ClearSelectedRoom();
    ClearUnitActors();
    if (ChunkBuilder) ChunkBuilder->SyncFromSubsystem();
    ADevilApproachesGameMode::RefreshHeartMPCFromSim(GetWorld());
    BindHUDCallbacks();
    if (ADevilApproachesHUD* H = Cast<ADevilApproachesHUD>(GetHUD()))
    {
        H->SetFlowState(EHUDFlowState::Playing);
    }
    if (UDungeonAudioSubsystem* AudioSub = GetGameInstance()->GetSubsystem<UDungeonAudioSubsystem>())
    {
        AudioSub->TransitionToMusicState(EDungeonMusicState::Calm);
    }
    PlaySfx(TEXT("SFX_CLAIM_CHIME_01"));
    Toast(TEXT("Campaign restarted. Expand the Deephold!"));
}

void ADungeonPlayerController::BroadcastUnitMood(ECharacterMood Mood, const FString& CueLine)
{
    for (auto& Pair : UnitActors)
    {
        if (!Pair.Value || Pair.Value->IsHidden()) continue;
        if (UCharacterFeedbackComponent* Feedback = Pair.Value->FindComponentByClass<UCharacterFeedbackComponent>())
        {
            Feedback->TriggerMood(Mood, CueLine);
        }
    }
}

void ADungeonPlayerController::QuickSave()
{
    UDungeonSimSubsystem* SimSub = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDungeonSimSubsystem>() : nullptr;
    if (!SimSub || SimSub->IsDebugInputFocused()) return;
    const auto Blob = SimSub->GetSim().saveSnapshot();
    TArray<uint8> Bytes;
    const uint32 Magic = Blob.magic;
    const uint32 Ver = Blob.version;
    const uint64 Check = Blob.checksum;
    const uint32 PayloadSize = static_cast<uint32>(Blob.payload.size());
    Bytes.Append(reinterpret_cast<const uint8*>(&Magic), sizeof(Magic));
    Bytes.Append(reinterpret_cast<const uint8*>(&Ver), sizeof(Ver));
    Bytes.Append(reinterpret_cast<const uint8*>(&Check), sizeof(Check));
    Bytes.Append(reinterpret_cast<const uint8*>(&PayloadSize), sizeof(PayloadSize));
    if (PayloadSize > 0)
    {
        Bytes.Append(Blob.payload.data(), PayloadSize);
    }
    if (FFileHelper::SaveArrayToFile(Bytes, *QuickSavePath()))
    {
        PlaySfx(TEXT("SFX_CLAIM_CHIME_01"));
        Toast(FString::Printf(TEXT("Quick Saved (%d bytes)"), Bytes.Num()));
    }
    else
    {
        PlaySfx(TEXT("SFX_ERROR_BUZZ_01"));
        Toast(TEXT("Quick Save failed"));
    }
}

void ADungeonPlayerController::QuickLoad()
{
    UDungeonSimSubsystem* SimSub = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDungeonSimSubsystem>() : nullptr;
    if (!SimSub || SimSub->IsDebugInputFocused()) return;
    TArray<uint8> Bytes;
    if (!FFileHelper::LoadFileToArray(Bytes, *QuickSavePath()) || Bytes.Num() < 20)
    {
        PlaySfx(TEXT("SFX_ERROR_BUZZ_01"));
        Toast(TEXT("No valid Quick Save found"));
        return;
    }
    devil::core::SaveBlob Blob;
    uint32 Offset = 0;
    FMemory::Memcpy(&Blob.magic, Bytes.GetData() + Offset, sizeof(Blob.magic)); Offset += sizeof(Blob.magic);
    FMemory::Memcpy(&Blob.version, Bytes.GetData() + Offset, sizeof(Blob.version)); Offset += sizeof(Blob.version);
    FMemory::Memcpy(&Blob.checksum, Bytes.GetData() + Offset, sizeof(Blob.checksum)); Offset += sizeof(Blob.checksum);
    uint32 PayloadSize = 0;
    FMemory::Memcpy(&PayloadSize, Bytes.GetData() + Offset, sizeof(PayloadSize)); Offset += sizeof(PayloadSize);
    if (Offset + PayloadSize != static_cast<uint32>(Bytes.Num()))
    {
        PlaySfx(TEXT("SFX_ERROR_BUZZ_01"));
        Toast(TEXT("Quick Save corrupted"));
        return;
    }
    Blob.payload.assign(Bytes.GetData() + Offset, Bytes.GetData() + Offset + PayloadSize);
    if (SimSub->GetSim().loadSnapshot(Blob))
    {
        // Enforce R6 Pause Lock Guard if Options modal is open
        SimSub->ReapplyOptionsPauseAfterLoad();
        LastSyncedSimTimeSec = SimSub->GetSim().simTimeSeconds();

        LastGoldMilliSeen = SimSub->GetSim().economy().getBalance(devil::core::ResourceType::Gold);
        bGoldBaselineSet = true;
        LastCompletedJobsSeen = SimSub->GetSim().scheduler().countByState(devil::core::JobState::Completed);
        CountCompletedJobsByKind(SimSub->GetSim().scheduler(), LastDigCompletedSeen, LastClaimCompletedSeen, LastFortifyCompletedSeen, LastDepositCompletedSeen);

        int64 FloorGoldTotal = 0;
        for (const auto& [Coord, Amount] : SimSub->GetSim().floorGold())
        {
            FloorGoldTotal += Amount;
        }
        LastFloorGoldTotal = FloorGoldTotal;
        bFloorGoldBaselineSet = true;
        LastActiveJobCount = SimSub->GetSim().scheduler().countByState(devil::core::JobState::Queued) +
                             SimSub->GetSim().scheduler().countByState(devil::core::JobState::Assigned);
        ClearSelectedRoom();
        ClearUnitActors();
        if (ChunkBuilder) ChunkBuilder->SyncFromSubsystem();
        ADevilApproachesGameMode::RefreshHeartMPCFromSim(GetWorld());
        BindHUDCallbacks();
        PlaySfx(TEXT("SFX_CLAIM_CHIME_01"));
        Toast(TEXT("Quick Save Loaded!"));
    }
    else
    {
        PlaySfx(TEXT("SFX_ERROR_BUZZ_01"));
        Toast(TEXT("Load rejected (checksum mismatch)"));
    }
}

void ADungeonPlayerController::Toast(const FString& Message)
{
    if (ADevilApproachesHUD* H = Cast<ADevilApproachesHUD>(GetHUD()))
    {
        H->ShowToast(Message);
    }
}

void ADungeonPlayerController::PlayerTick(float DeltaTime)
{
    Super::PlayerTick(DeltaTime);
    TickGalleryStage(DeltaTime);
    BindHUDCallbacks();

    UDungeonSimSubsystem* SimSub = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDungeonSimSubsystem>() : nullptr;
    CurrentMouseCursor = SimSub && SimSub->GetSim().heldCrew() != 0
        ? EMouseCursor::GrabHandClosed : DefaultMouseCursor.GetValue();
    const bool bDebugInputFocused = SimSub && SimSub->IsDebugInputFocused();
    const bool bOptionsOpen = SimSub && SimSub->IsOptionsOpen();
    const bool bCreatureView = IsInCreatureView();
    if (bCreatureView && WasInputKeyJustPressed(EKeys::Escape))
    {
        ExitCreatureView();
    }

    if (SimSub && !bDebugInputFocused && !bCreatureView)
    {
        if (WasInputKeyJustPressed(EKeys::O))
        {
            SimSub->SetOptionsOpen(!SimSub->IsOptionsOpen());
            PlaySfx(TEXT("SFX_UI_CLICK_01"));
        }
        if (WasInputKeyJustPressed(EKeys::F12))
        {
            SimSub->ToggleDebugPanel();
            PlaySfx(TEXT("SFX_UI_CLICK_01"));
        }
        if (WasInputKeyJustPressed(EKeys::Escape))
        {
            if (SimSub->IsOptionsOpen())
            {
                SimSub->SetOptionsOpen(false);
                PlaySfx(TEXT("SFX_ROOM_SELECT_01"));
            }
            else if (SimSub->IsMenuBarOpen())
            {
                SimSub->SetMenuBarOpen(false);
                PlaySfx(TEXT("SFX_ROOM_SELECT_01"));
            }
            else if (SimSub->IsCrewRosterOpen())
            {
                ToggleCrewRoster();
            }
            else if (SimSub->IsDebugPanelOpen())
            {
                SimSub->SetDebugPanelOpen(false);
                PlaySfx(TEXT("SFX_ROOM_SELECT_01"));
            }
        }
    }

    if (!bDebugInputFocused && !bOptionsOpen && !bCreatureView)
    {
        if (WasInputKeyJustPressed(EKeys::One))    SelectTool(EBuildTool::DigClaim);
        if (WasInputKeyJustPressed(EKeys::Two))    SelectTool(EBuildTool::Treasury);
        if (WasInputKeyJustPressed(EKeys::Three))  SelectTool(EBuildTool::Lair);
        if (WasInputKeyJustPressed(EKeys::Four))   SelectTool(EBuildTool::AnimalPen);
        if (WasInputKeyJustPressed(EKeys::Five))   SelectTool(EBuildTool::TrainingChamber);
        if (WasInputKeyJustPressed(EKeys::Six))    SelectTool(EBuildTool::Archive);
        if (WasInputKeyJustPressed(EKeys::Seven))  SelectTool(EBuildTool::Workshop);
        if (WasInputKeyJustPressed(EKeys::Eight))  SelectTool(EBuildTool::Door);
        if (WasInputKeyJustPressed(EKeys::Nine))   SelectTool(EBuildTool::Trap);
        if (WasInputKeyJustPressed(EKeys::Seven))  SelectTool(EBuildTool::Stockpile);
        if (WasInputKeyJustPressed(EKeys::R))      HireDelver();
        if (WasInputKeyJustPressed(EKeys::T))      HireBrute();
        if (WasInputKeyJustPressed(EKeys::C))      ToggleCrewRoster();
        if (WasInputKeyJustPressed(EKeys::G))      ToggleDebugQueueOverlay();
        if (WasInputKeyJustPressed(EKeys::B))      TriggerTestRaid();
        if (WasInputKeyJustPressed(EKeys::Tab) && SimSub)
        {
            SimSub->ToggleSidebarCollapsed();
            PlaySfx(TEXT("SFX_UI_CLICK_01"));
        }
        if (WasInputKeyJustPressed(EKeys::Enter))
        {
            if (LastOutcomeSeen == devil::core::CampaignOutcome::Victory ||
                LastOutcomeSeen == devil::core::CampaignOutcome::Defeat)
            {
                RestartAfterOutcome();
            }
        }
        if (WasInputKeyJustPressed(EKeys::Hyphen)) AdjustSpeed(false);
        if (WasInputKeyJustPressed(EKeys::Equals)) AdjustSpeed(true);
    }

    // Advance live authoritative 20 Hz simulation
    float SimDelta = 0.0f;
    if (SimSub)
    {
        SimSub->AdvanceSimulation(DeltaTime);
        const auto& Sim = SimSub->GetSim();
        const int32 SpeedMult = SimSub->IsEffectivePaused() ? 0 : Sim.speedMultiplier();
        SimDelta = (SpeedMult <= 0 || Sim.outcome() != devil::core::CampaignOutcome::InProgress)
            ? 0.0f
            : DeltaTime * static_cast<float>(SpeedMult);
        LastSyncedSimTimeSec = Sim.simTimeSeconds();

        const int64 GoldNow = Sim.economy().getBalance(devil::core::ResourceType::Gold);
        if (!bGoldBaselineSet)
        {
            LastGoldMilliSeen = GoldNow;
            bGoldBaselineSet = true;
        }

        const uint64 CompletedNow = Sim.scheduler().countByState(devil::core::JobState::Completed);
        const size_t ActiveJobCountNow = Sim.scheduler().countByState(devil::core::JobState::Queued) +
                                         Sim.scheduler().countByState(devil::core::JobState::Assigned);
        size_t DigCompletedNow = 0, ClaimCompletedNow = 0, FortifyCompletedNow = 0, DepositCompletedNow = 0;
        CountCompletedJobsByKind(Sim.scheduler(), DigCompletedNow, ClaimCompletedNow, FortifyCompletedNow, DepositCompletedNow);

        int64 FloorGoldTotalNow = 0;
        for (const auto& [Coord, Amount] : Sim.floorGold())
        {
            FloorGoldTotalNow += Amount;
        }
        if (!bFloorGoldBaselineSet)
        {
            LastFloorGoldTotal = FloorGoldTotalNow;
            bFloorGoldBaselineSet = true;
        }

        const bool bFloorGoldChanged = (FloorGoldTotalNow != LastFloorGoldTotal);
        const bool bJobsChanged = (CompletedNow != LastCompletedJobsSeen) || (ActiveJobCountNow != LastActiveJobCount);
        const bool bDigCompleted = (DigCompletedNow > LastDigCompletedSeen);
        const bool bClaimCompleted = (ClaimCompletedNow > LastClaimCompletedSeen);
        const bool bDepositCompleted = (DepositCompletedNow > LastDepositCompletedSeen);

        if (bJobsChanged || bFloorGoldChanged)
        {
            if (ChunkBuilder) ChunkBuilder->SyncFromSubsystem();
        }

        if (bDepositCompleted)
        {
            const int64 Deposited = (GoldNow - LastGoldMilliSeen) / devil::core::kMilliScale;
            PlaySfxVaried(TEXT("SFX_COIN_DEPOSIT"), 2);
            if (Deposited > 0)
            {
                Toast(FString::Printf(TEXT("Gold deposited! (+%lldG)"), Deposited));
            }
            else
            {
                Toast(TEXT("Gold deposited!"));
            }
        }
        else if (FloorGoldTotalNow > LastFloorGoldTotal)
        {
            PlaySfxVaried(TEXT("SFX_GOLD_DROP"), 3);
        }

        if (bClaimCompleted)
        {
            PlaySfx(TEXT("SFX_CLAIM_CHIME_01"));
            BroadcastUnitMood(ECharacterMood::Satisfied, TEXT("Tile claimed."));
        }

        if (FortifyCompletedNow > LastFortifyCompletedSeen)
        {
            PlaySfx(TEXT("SFX_WALL_FORTIFY_01"));
        }

        if (bDigCompleted)
        {
            PlaySfxVaried(TEXT("SFX_WALL_CRUMBLE"), 2);
            const int32 Seepage = Sim.lastGoldSeepage();
            if (Seepage >= 25)
            {
                PlaySfxVaried(TEXT("SFX_GOLD_DROP"), 3);
                Toast(FString::Printf(TEXT("Rich gold seam struck! (+%dG seepage)"), Seepage));
            }
            BroadcastUnitMood(ECharacterMood::Satisfied, TEXT("Excavation complete."));
        }

        LastCompletedJobsSeen = CompletedNow;
        LastDigCompletedSeen = DigCompletedNow;
        LastClaimCompletedSeen = ClaimCompletedNow;
        LastFortifyCompletedSeen = FortifyCompletedNow;
        LastDepositCompletedSeen = DepositCompletedNow;
        LastFloorGoldTotal = FloorGoldTotalNow;
        LastActiveJobCount = ActiveJobCountNow;
        LastGoldMilliSeen = GoldNow;

        if (SelectedRoomId != 0 && Sim.rooms().getRoom(SelectedRoomId) == nullptr)
        {
            ClearSelectedRoom();
        }

        const std::vector<devil::core::EntityId> EmergedIds = SimSub->ConsumeRecentlyEmergedIds();
        if (!EmergedIds.empty())
        {
            for (const devil::core::EntityId NewEid : EmergedIds)
            {
                UnitEmergenceTimers.Add(static_cast<uint64>(NewEid), 0.60f);
            }
            PlaySfx(TEXT("SFX_CLAIM_CHIME_01"));
            BroadcastUnitMood(ECharacterMood::Approving, TEXT("New recruit emerged from the Dungeon Heart!"));
        }

        SyncUnitActors(SimDelta);
        if (IsInCreatureView())
        {
            UpdateCreatureView(DeltaTime, SimDelta);
        }
        SyncHUDAndAudio(DeltaTime);
    }

    if (IsInCreatureView()) return;

    if (SimSub && SimSub->GetMenuFlowPhase() != EMenuFlowPhase::InGame && StrategyCam)
    {
        const auto Phase = SimSub->GetMenuFlowPhase();
        if (Phase == EMenuFlowPhase::MainMenu || Phase == EMenuFlowPhase::LoadingIntoGame)
        {
            bShowMouseCursor = true;
            if (SelectedRoomId != 0) ClearSelectedRoom();
            bGlideInitialized = false;
            if (IsValid(GalleryPreviewActor))
            {
                return;
            }
            if (Phase == EMenuFlowPhase::MainMenu && IsInputKeyDown(EKeys::RightMouseButton))
            {
                float DX = 0.0f, DY = 0.0f;
                GetInputMouseDelta(DX, DY);
                SimSub->SyncedOrbitYawDeg = FMath::Fmod(SimSub->SyncedOrbitYawDeg + DX * 0.35f + 360.0f, 360.0f);
            }
            else
            {
                SimSub->SyncedOrbitYawDeg = FMath::Fmod(SimSub->SyncedOrbitYawDeg + DeltaTime * 6.0f, 360.0f);
            }
            const float TileCm = static_cast<float>(SimSub->GetSim().grid().tileSizeCm());
            const auto& HeartCoord = SimSub->GetSim().genReport().heartCoord;
            const FVector HeartTarget((HeartCoord.x + 0.5f) * TileCm, (HeartCoord.y + 0.5f) * TileCm, 110.0f);
            const float Rad = FMath::DegreesToRadians(SimSub->SyncedOrbitYawDeg);
            const FVector CamPos = HeartTarget + FVector(FMath::Cos(Rad) * 520.0f, FMath::Sin(Rad) * 520.0f, 165.0f);
            StrategyCam->SetActorLocationAndRotation(CamPos, (HeartTarget - CamPos).Rotation());
            return;
        }
        if (Phase == EMenuFlowPhase::CameraGlideToRTS)
        {
            if (!bGlideInitialized)
            {
                GlideStartLoc = StrategyCam->GetActorLocation();
                GlideStartRot = StrategyCam->GetActorRotation();
                GlideElapsedSec = 0.0f;
                bGlideInitialized = true;
            }
            GlideElapsedSec += DeltaTime;
            const float Alpha = FMath::InterpEaseInOut(0.0f, 1.0f, FMath::Clamp(GlideElapsedSec / 1.4f, 0.0f, 1.0f), 2.5f);
            const FRotator TargetRot(CameraPitchDeg, CameraYawDeg, 0.0f);
            const FVector TargetLoc = FocusPoint - TargetRot.Vector() * CameraDistance;
            StrategyCam->SetActorLocationAndRotation(
                FMath::Lerp(GlideStartLoc, TargetLoc, Alpha),
                FMath::Lerp(GlideStartRot, TargetRot, Alpha));
            if (GlideElapsedSec >= 1.4f)
            {
                bGlideInitialized = false;
                SimSub->SetMenuFlowPhase(EMenuFlowPhase::InGame);
                RestoreStrategyInput();
            }
            return;
        }
    }

    if (StrategyCam)
    {
        if (!bDebugInputFocused)
        {
            const FRotator YawRot(0.0f, CameraYawDeg, 0.0f);
            const FVector Forward = FRotationMatrix(YawRot).GetUnitAxis(EAxis::X);
            const FVector Right = FRotationMatrix(YawRot).GetUnitAxis(EAxis::Y);

            FVector Move = FVector::ZeroVector;
            if (IsInputKeyDown(EKeys::W) || IsInputKeyDown(EKeys::Up))    Move += Forward;
            if (IsInputKeyDown(EKeys::S) || IsInputKeyDown(EKeys::Down))  Move -= Forward;
            if (IsInputKeyDown(EKeys::D) || IsInputKeyDown(EKeys::Right)) Move += Right;
            if (IsInputKeyDown(EKeys::A) || IsInputKeyDown(EKeys::Left))  Move -= Right;

            if (!Move.IsNearlyZero()) FocusPoint += Move.GetSafeNormal() * PanSpeed * DeltaTime;
            if (IsInputKeyDown(EKeys::Q)) CameraYawDeg -= 60.0f * DeltaTime;
            if (IsInputKeyDown(EKeys::E)) CameraYawDeg += 60.0f * DeltaTime;
        }

        CameraDistance = FMath::FInterpTo(CameraDistance, TargetCameraDistance, DeltaTime, 12.0f);

        float MaxX = 12800.0f;
        float MaxY = 12800.0f;
        if (SimSub)
        {
            const auto& Grid = SimSub->GetSim().grid();
            const float TileCm = FMath::Max(10.0f, static_cast<float>(Grid.tileSizeCm()));
            MaxX = FMath::Max(TileCm, static_cast<float>(Grid.width()) * TileCm);
            MaxY = FMath::Max(TileCm, static_cast<float>(Grid.height()) * TileCm);
        }
        FocusPoint.X = FMath::Clamp(FocusPoint.X, 0.0f, MaxX);
        FocusPoint.Y = FMath::Clamp(FocusPoint.Y, 0.0f, MaxY);

        UpdateCameraTransform();
        UpdateHoveredTile();
    }

    if (ChunkBuilder)
    {
        ChunkBuilder->TickHighlights(DeltaTime);
        ChunkBuilder->TickCrumbleShards(SimDelta);

        const float TileCm = SimSub ? static_cast<float>(SimSub->GetSim().grid().tileSizeCm()) : 200.0f;
        const bool bRoomMode = (ActiveTool != EBuildTool::DigClaim);

        const bool bShowReticle = bHasHoveredTile && SimSub && StrategyCam;
        const bool bCyanHighlight = bShowReticle &&
            (HoveredUnitId != 0 || SimSub->GetSim().grid().getRoomId(HoveredTile.x, HoveredTile.y) != 0);
        const FVector ViewLocation = StrategyCam ? StrategyCam->GetActorLocation() : FVector::ZeroVector;
        ChunkBuilder->UpdateHoverReticle(bShowReticle, HoveredTile, TileCm, ViewLocation, bRoomMode, bCyanHighlight);

        if (bIsDragSelecting)
        {
            if (SimSub && (SimSub->IsOptionsOpen() || SimSub->IsMenuBarOpen() || SimSub->IsDebugPanelOpen()))
            {
                bIsDragSelecting = false;
                ChunkBuilder->UpdateDragSelectionPreview(false, {0, 0}, {0, 0}, TileCm, bRoomMode);
            }
            else
            {
                if (bHasHoveredTile) DragCurrentTile = HoveredTile;
                devil::core::TileCoord MinT, MaxT;
                GetDragRect(MinT, MaxT);
                ChunkBuilder->UpdateDragSelectionPreview(true, MinT, MaxT, TileCm, bRoomMode);

                // Acknowledge valid tiles inside the dragged boundary live in the HUD tile readout
                if (SimSub)
                {
                    const auto& Grid = SimSub->GetSim().grid();
                    int32 ValidCount = 0;
                    int32 TotalCount = 0;
                    for (int32 y = MinT.y; y <= MaxT.y; ++y)
                    {
                        for (int32 x = MinT.x; x <= MaxT.x; ++x)
                        {
                            ++TotalCount;
                            if (!Grid.inBounds(x, y)) continue;
                            const auto Mat = Grid.getMaterial(x, y);
                            const auto Own = Grid.getOwner(x, y);
                            const auto Vis = Grid.getVisibility(x, y);
                            if (bRoomMode)
                            {
                                if (Own == devil::core::FactionId::Player && Mat == devil::core::Material::Empty && Grid.getRoomId(x, y) == 0)
                                {
                                    ++ValidCount;
                                }
                            }
                            else
                            {
                                const bool bUnbreakable = (Mat == devil::core::Material::Bedrock || Mat == devil::core::Material::SolidRock);
                                const bool bDiggable = (Vis == devil::core::Visibility::Unexplored) ||
                                                       (!bUnbreakable && Mat != devil::core::Material::Empty && Mat != devil::core::Material::Rubble);
                                const bool bClaimable = (Mat == devil::core::Material::Empty && Own != devil::core::FactionId::Player);
                                if (!bUnbreakable && (bDiggable || bClaimable))
                                {
                                    ++ValidCount;
                                }
                            }
                        }
                    }
                    const int32 BoxW = MaxT.x - MinT.x + 1;
                    const int32 BoxH = MaxT.y - MinT.y + 1;
                    const int32 Skipped = TotalCount - ValidCount;
                    if (bRoomMode)
                    {
                        HoveredTileInfo = FString::Printf(TEXT("%s %dx%d | %d valid tile(s) in boundary"), *GetActiveToolName(), BoxW, BoxH, ValidCount);
                    }
                    else if (Skipped > 0)
                    {
                        HoveredTileInfo = FString::Printf(TEXT("Dig Boundary %dx%d | %d diggable (%d skipped)"), BoxW, BoxH, ValidCount, Skipped);
                    }
                    else
                    {
                        HoveredTileInfo = FString::Printf(TEXT("Dig Boundary %dx%d | %d tile(s) acknowledged"), BoxW, BoxH, ValidCount);
                    }
                }
            }
        }
        else
        {
            ChunkBuilder->UpdateDragSelectionPreview(false, {0, 0}, {0, 0}, TileCm, bRoomMode);
        }
    }
}

void ADungeonPlayerController::UpdateCameraTransform()
{
    if (!StrategyCam) return;
    const FRotator OrbitRot(CameraPitchDeg, CameraYawDeg, 0.0f);
    StrategyCam->SetActorLocationAndRotation(FocusPoint - OrbitRot.Vector() * CameraDistance, OrbitRot);
}

void ADungeonPlayerController::UpdateHoveredTile()
{
    bHasHoveredTile = false;
    HoveredUnitId = 0;
    HoveredTileInfo.Reset();

    UDungeonSimSubsystem* SimSub = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDungeonSimSubsystem>() : nullptr;
    if (!SimSub) return;

    const ADevilApproachesHUD* HUD = Cast<ADevilApproachesHUD>(GetHUD());
    if (SimSub->IsOptionsOpen() || SimSub->IsMenuBarOpen() || SimSub->IsDebugPanelOpen() ||
        SimSub->IsCrewRosterOpen() || (HUD && HUD->GetFlowState() != EHUDFlowState::Playing))
    {
        SimSub->SetHoveredTileSummary(HoveredTileInfo, HoveredTile, false);
        return;
    }

    float MouseX = 0.0f, MouseY = 0.0f;
    int32 ViewWidth = 0, ViewHeight = 0;
    GetViewportSize(ViewWidth, ViewHeight);
    if (!GetMousePosition(MouseX, MouseY) || MouseX < 0.0f || MouseY < 0.0f ||
        MouseX >= ViewWidth || MouseY >= ViewHeight || (HUD && HUD->IsPointInHUDChrome(MouseX, MouseY)))
    {
        SimSub->SetHoveredTileSummary(HoveredTileInfo, HoveredTile, false);
        return;
    }

    const auto& Sim = SimSub->GetSim();
    const auto& Grid = Sim.grid();

    bool bPicked = false;
    devil::core::TileCoord PickedTile{0, 0};

    FHitResult Hit;
    if (GetHitResultUnderCursor(ECC_Visibility, false, Hit) && Hit.bBlockingHit)
    {
        AActor* HitActor = Hit.GetActor();
        if (HitActor)
        {
            for (const auto& Pair : UnitActors)
            {
                if (Pair.Value == HitActor)
                {
                    HoveredUnitId = Pair.Key;
                    break;
                }
            }
        }

        if (HoveredUnitId != 0)
        {
            const FVector ActorLoc = HitActor->GetActorLocation();
            const auto UnitTile = Grid.worldCmToTile(ActorLoc.X, ActorLoc.Y);
            if (Grid.inBounds(UnitTile.x, UnitTile.y))
            {
                PickedTile = UnitTile;
                bPicked = true;
            }
            else
            {
                const auto ImpactTile = Grid.worldCmToTile(Hit.ImpactPoint.X, Hit.ImpactPoint.Y);
                if (Grid.inBounds(ImpactTile.x, ImpactTile.y))
                {
                    PickedTile = ImpactTile;
                    bPicked = true;
                }
            }
        }
        else
        {
            const FVector Sample = Hit.ImpactPoint - Hit.ImpactNormal * 2.0f;
            const auto SampleTile = Grid.worldCmToTile(Sample.X, Sample.Y);
            if (Grid.inBounds(SampleTile.x, SampleTile.y))
            {
                PickedTile = SampleTile;
                bPicked = true;
            }
        }
    }

    if (!bPicked)
    {
        FVector WorldOrigin, WorldDir;
        if (DeprojectMousePositionToWorld(WorldOrigin, WorldDir) && FMath::Abs(WorldDir.Z) >= KINDA_SMALL_NUMBER)
        {
            const float TWall = (220.0f - WorldOrigin.Z) / WorldDir.Z;
            if (TWall > 0.0f)
            {
                const FVector HitWall = WorldOrigin + WorldDir * TWall;
                const auto TileTop = Grid.worldCmToTile(HitWall.X, HitWall.Y);
                if (Grid.inBounds(TileTop.x, TileTop.y))
                {
                    const devil::core::Material TopMat = Grid.getMaterial(TileTop.x, TileTop.y);
                    if (TopMat == devil::core::Material::Bedrock ||
                        TopMat == devil::core::Material::SolidRock ||
                        TopMat == devil::core::Material::Dirt ||
                        TopMat == devil::core::Material::OreVein ||
                        TopMat == devil::core::Material::GoldSeam)
                    {
                        PickedTile = TileTop;
                        bPicked = true;
                    }
                }
            }

            if (!bPicked)
            {
                const float TFloor = -WorldOrigin.Z / WorldDir.Z;
                if (TFloor > 0.0f)
                {
                    const FVector HitFloor = WorldOrigin + WorldDir * TFloor;
                    const auto TileFloor = Grid.worldCmToTile(HitFloor.X, HitFloor.Y);
                    if (Grid.inBounds(TileFloor.x, TileFloor.y))
                    {
                        PickedTile = TileFloor;
                        bPicked = true;
                    }
                }
            }
        }
    }

    if (!bPicked)
    {
        SimSub->SetHoveredTileSummary(HoveredTileInfo, HoveredTile, false);
        return;
    }

    bHasHoveredTile = true;
    HoveredTile = PickedTile;
    const devil::core::RoomId Rid = Grid.getRoomId(PickedTile.x, PickedTile.y);
    const devil::core::RoomInstance* Room = Rid ? Sim.rooms().getRoom(Rid) : nullptr;
    const devil::core::Material HoveredMat = Grid.getMaterial(PickedTile.x, PickedTile.y);
    const devil::core::CellState* HoveredCell = Grid.getCell(PickedTile.x, PickedTile.y);
    const bool bExploredHover = Grid.getVisibility(PickedTile.x, PickedTile.y) != devil::core::Visibility::Unexplored;
    FString TileSuffix;
    if (bExploredHover && HoveredCell)
    {
        if (HoveredMat == devil::core::Material::OreVein || HoveredMat == devil::core::Material::GoldSeam)
        {
            TileSuffix = FString::Printf(TEXT(" (Reserve: %d)"), HoveredCell->reserve);
        }
        else if (HoveredCell->fortified || HoveredCell->wallLevel > 0)
        {
            TileSuffix = FString::Printf(TEXT(" (Wall Lv.%d)"), static_cast<int32>(FMath::Max<uint8>(1, HoveredCell->wallLevel)));
        }
    }

    if (HoveredUnitId != 0)
    {
        const auto It = Sim.creatures().find(HoveredUnitId);
        if (It != Sim.creatures().end())
        {
            const FString UnitName = UTF8_TO_TCHAR(It->second.name().c_str());
            HoveredTileInfo = FString::Printf(TEXT("#%llu %s (Lv.%d)  |  (%d, %d)  %s%s  |  Room: %s"),
                static_cast<unsigned long long>(HoveredUnitId),
                *UnitName,
                It->second.level(),
                PickedTile.x, PickedTile.y,
                MaterialLabel(HoveredMat),
                *TileSuffix,
                Room ? RoomLabel(Room->type) : TEXT("None"));
        }
    }
    if (HoveredTileInfo.IsEmpty())
    {
        if (!bExploredHover)
        {
            HoveredTileInfo = FString::Printf(TEXT("(%d, %d)  Unexplored"), PickedTile.x, PickedTile.y);
        }
        else
        {
            HoveredTileInfo = FString::Printf(TEXT("(%d, %d)  %s%s  |  Room: %s"),
                PickedTile.x, PickedTile.y,
                MaterialLabel(HoveredMat),
                *TileSuffix,
                Room ? RoomLabel(Room->type) : TEXT("None"));
        }
    }

    SimSub->SetHoveredTileSummary(HoveredTileInfo, HoveredTile, true);
}

void ADungeonPlayerController::SyncUnitActors(float SimDelta)
{
    UWorld* World = GetWorld();
    UDungeonSimSubsystem* SimSub = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDungeonSimSubsystem>() : nullptr;
    if (!World || !SimSub) return;

    const auto& Sim = SimSub->GetSim();
    const float TileCm = static_cast<float>(Sim.grid().tileSizeCm());
    const FVector HeartPos((Sim.genReport().heartCoord.x + 0.5f) * TileCm, (Sim.genReport().heartCoord.y + 0.5f) * TileCm, 0.0f);
    const bool bPaused = (SimDelta <= 0.0f);
    const float AnimRate = bPaused ? 0.0f : FMath::Clamp(static_cast<float>(Sim.speedMultiplier()), 1.0f, 4.0f);

    // Remove stale unit actors on death or save/load reload
    TArray<uint64> StaleIds;
    for (auto& Pair : UnitActors)
    {
        if (Sim.creatures().find(Pair.Key) == Sim.creatures().end())
        {
            if (Pair.Value) Pair.Value->Destroy();
            StaleIds.Add(Pair.Key);
        }
    }
    for (uint64 Id : StaleIds)
    {
        UnitActors.Remove(Id);
        UnitBaseZ.Remove(Id);
        UnitAnimStates.Remove(Id);
        UnitSpecies.Remove(Id);
        UnitWanderTargets.Remove(Id);
        UnitWanderWait.Remove(Id);
        DelverLanternMeshes.Remove(Id);
        DelverLanternLights.Remove(Id);
        UnitCarryGoldMeshes.Remove(Id);
        UnitEmergenceTimers.Remove(Id);
        if (HoveredUnitId == Id)
        {
            HoveredUnitId = 0;
        }
    }

    const bool bCombatActive = Sim.isWaveActive() || !Sim.activeRaiders().empty();

    for (const auto& [eid, creature] : Sim.creatures())
    {
        ASkeletalMeshActor* Actor = nullptr;
        if (ASkeletalMeshActor** Found = UnitActors.Find(eid))
        {
            const devil::core::SpeciesId* TrackedSpecies = UnitSpecies.Find(eid);
            if (*Found && IsValid(*Found) && TrackedSpecies && *TrackedSpecies == creature.species())
            {
                Actor = *Found;
            }
            else
            {
                if (*Found && IsValid(*Found))
                {
                    (*Found)->Destroy();
                }
                UnitActors.Remove(eid);
                UnitBaseZ.Remove(eid);
                UnitAnimStates.Remove(eid);
                UnitSpecies.Remove(eid);
                DelverLanternMeshes.Remove(eid);
                DelverLanternLights.Remove(eid);
                UnitCarryGoldMeshes.Remove(eid);
                if (HoveredUnitId == eid)
                {
                    HoveredUnitId = 0;
                }
            }
        }

        const FDevilUnitCatalogEntry* CatalogEntry = FDevilUnitCatalog::Get().FindBySpecies(creature.species());

        if (!Actor)
        {
            USkeletalMesh* SkelMesh = LoadUnitSkeletalMesh(creature.species());
            if (!SkelMesh) continue;
            const FBox Bounds = SkelMesh->GetBounds().GetBox();
            const float RawH = FMath::Max(Bounds.GetSize().Z, 1.0f);
            const float TargetH = CatalogEntry ? CatalogEntry->TargetHeightCm : 182.0f;
            const float Scale = TargetH / RawH;
            const float StationAngle = static_cast<float>(eid) * 1.7f;
            const float BaseZ = -Bounds.Min.Z * Scale;
            const FVector Spawn = HeartPos + FVector(FMath::Cos(StationAngle) * 245.0f, FMath::Sin(StationAngle) * 245.0f, BaseZ);

            Actor = World->SpawnActor<ASkeletalMeshActor>(Spawn, FRotator(0.0f, FMath::RadiansToDegrees(StationAngle) + kForwardYawOffsetDeg, 0.0f));
            if (Actor && Actor->GetSkeletalMeshComponent())
            {
                USkeletalMeshComponent* SkelComp = Actor->GetSkeletalMeshComponent();
                SkelComp->SetMobility(EComponentMobility::Movable);
                SkelComp->SetSkeletalMesh(SkelMesh);
                SkelComp->SetAnimationMode(EAnimationMode::AnimationSingleNode);
                // Receive dungeon lights (Channel 0 + 1) and cast crisp dynamic shadows through ground-level volumetric mist
                SkelComp->SetLightingChannels(true, true, false);
                SkelComp->SetCastShadow(true);
                SkelComp->bCastDynamicShadow = true;
                Actor->SetActorScale3D(FVector(Scale));

                if (UAnimSequence* IdleSeq = LoadUnitAnim(creature.species(), EUnitAnimState::Idle))
                {
                    SkelComp->PlayAnimation(IdleSeq, true);
                }

                if (UCapsuleComponent* PickCapsule = NewObject<UCapsuleComponent>(Actor, TEXT("PickCapsule")))
                {
                    const float SafeScale = FMath::Max(Scale, 0.01f);
                    PickCapsule->SetupAttachment(Actor->GetRootComponent());
                    PickCapsule->InitCapsuleSize(38.0f / SafeScale, 95.0f / SafeScale);
                    PickCapsule->SetRelativeLocation(FVector(0.0f, 0.0f, (95.0f / SafeScale) + Bounds.Min.Z));
                    PickCapsule->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
                    PickCapsule->SetCollisionResponseToAllChannels(ECR_Ignore);
                    PickCapsule->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
                    PickCapsule->RegisterComponent();
                }

                if (UCharacterFeedbackComponent* Feedback = NewObject<UCharacterFeedbackComponent>(Actor, TEXT("CharacterFeedback")))
                {
                    Feedback->SetArchetypeId(UnitArchetypeId(creature.species()));
                    Actor->AddInstanceComponent(Feedback);
                    Feedback->RegisterComponent();
                }

                if (creature.species() == devil::core::SpeciesId::Delver)
                {
                    // Approved CREW_01_DELVER carries a sculpted glowing caged lantern in his left hand (hand_l / lantern_l).
                    // Attach a warm non-shadow-casting point light directly to that lantern bone (no crude sphere overlay).
                    const FName LanternSocket = SkelComp->DoesSocketExist(TEXT("lantern_l")) ? TEXT("lantern_l") : TEXT("hand_l");
                    if (UPointLightComponent* LanternLight = NewObject<UPointLightComponent>(Actor, TEXT("HandLanternLight")))
                    {
                        LanternLight->SetMobility(EComponentMobility::Movable);
                        LanternLight->SetCastShadows(false);
                        LanternLight->SetCastVolumetricShadow(false);
                        LanternLight->SetLightingChannels(true, false, false);
                        LanternLight->SetLightColor(FLinearColor(1.0f, 0.62f, 0.22f));
                        LanternLight->SetIntensity(1100.0f);
                        LanternLight->SetAttenuationRadius(360.0f);
                        LanternLight->SetSourceRadius(8.0f);
                        LanternLight->SetupAttachment(SkelComp, LanternSocket);
                        LanternLight->SetRelativeLocation(FVector::ZeroVector);
                        LanternLight->RegisterComponent();
                        DelverLanternLights.Add(eid, LanternLight);
                    }
                }

                UnitActors.Add(eid, Actor);
                UnitBaseZ.Add(eid, BaseZ);
                UnitAnimStates.Add(eid, EUnitAnimState::Idle);
                UnitSpecies.Add(eid, creature.species());
            }
        }

        if (!Actor) continue;
        USkeletalMeshComponent* SkelComp = Actor->GetSkeletalMeshComponent();
        if (!SkelComp) continue;

        const bool bShouldHide = eid == Sim.heldCrew() || (eid == Sim.controlledCrew() && IsInCreatureView()) ||
            creature.hasLeft() || !creature.isAlive();
        Actor->SetActorHiddenInGame(bShouldHide);
        Actor->SetActorEnableCollision(!bShouldHide);
        SyncDelverLanternVisibility(eid, !bShouldHide);

        // R3.4 Physical Gold Carry Mesh on hand_l (hand_r holds Delver lantern)
        const auto& CarryGoldMap = SimSub->GetWorkerCarryGold();
        const auto CarryIt = CarryGoldMap.find(eid);
        const bool bCarryingGold = (!bShouldHide && CarryIt != CarryGoldMap.end() && CarryIt->second > 0);
        bool& bWasCarrying = UnitWasCarryingGold.FindOrAdd(eid);
        if (bCarryingGold != bWasCarrying)
        {
            bWasCarrying = bCarryingGold;
            PlaySfxVaried(bCarryingGold ? TEXT("SFX_GOLD_PICKUP") : TEXT("SFX_GOLD_DROP"), 3);
        }
        UStaticMeshComponent* CarryMesh = UnitCarryGoldMeshes.FindRef(eid).Get();
        if (bCarryingGold)
        {
            if (!CarryMesh)
            {
                if (UStaticMesh* GoldSphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere")))
                {
                    CarryMesh = NewObject<UStaticMeshComponent>(Actor, TEXT("CarryGoldMesh"));
                    if (CarryMesh)
                    {
                        CarryMesh->SetStaticMesh(GoldSphere);
                        CarryMesh->SetMobility(EComponentMobility::Movable);
                        CarryMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                        CarryMesh->SetCastShadow(false);
                        CarryMesh->SetupAttachment(SkelComp, TEXT("hand_l"));
                        CarryMesh->SetUsingAbsoluteScale(true);
                        CarryMesh->SetWorldScale3D(FVector(0.20f, 0.16f, 0.14f));
                        CarryMesh->SetRelativeLocation(FVector::ZeroVector);
                        if (UMaterialInterface* BasePBR = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
                        {
                            if (UMaterialInstanceDynamic* GoldDyn = UMaterialInstanceDynamic::Create(BasePBR, Actor))
                            {
                                GoldDyn->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.95f, 0.72f, 0.14f, 1.0f));
                                CarryMesh->SetMaterial(0, GoldDyn);
                            }
                        }
                        CarryMesh->RegisterComponent();
                        UnitCarryGoldMeshes.Add(eid, CarryMesh);
                    }
                }
            }
            if (CarryMesh)
            {
                CarryMesh->SetVisibility(true);
            }
        }
        else if (CarryMesh)
        {
            if (bShouldHide || !creature.isAlive())
            {
                CarryMesh->DestroyComponent();
                UnitCarryGoldMeshes.Remove(eid);
            }
            else
            {
                CarryMesh->SetVisibility(false);
            }
        }

        if (bShouldHide) continue;

        // R1 Pause Freeze: freeze skeletal playback and skip all movement/timers/bobbing/rotation
        if (bPaused)
        {
            SkelComp->bPauseAnims = true;
            SkelComp->GlobalAnimRateScale = 0.0f;
            continue;
        }

        SkelComp->bPauseAnims = false;
        SkelComp->GlobalAnimRateScale = AnimRate;

        const float BaseZ = UnitBaseZ.FindRef(eid);
        const FVector Cur = Actor->GetActorLocation();

        const devil::core::JobId Jid = Sim.scheduler().activeJobForWorker(eid);
        const devil::core::JobRecord* Job = Jid ? Sim.scheduler().getJob(Jid) : nullptr;
        const bool bWallJob = (Job != nullptr) && (Job->kind == devil::core::JobKind::Dig || Job->kind == devil::core::JobKind::Fortify);

        FVector TileCenter = HeartPos;
        FVector Target = HeartPos;
        if (Job)
        {
            TileCenter = FVector((Job->target.x + 0.5f) * TileCm, (Job->target.y + 0.5f) * TileCm, BaseZ);
            if (bWallJob)
            {
                FVector ApproachDir = Cur - TileCenter;
                ApproachDir.Z = 0.0f;
                if (ApproachDir.IsNearlyZero())
                {
                    ApproachDir = FVector(-1.0f, 0.0f, 0.0f);
                }
                Target = TileCenter + ApproachDir.GetSafeNormal() * 115.0f;
            }
            else
            {
                Target = TileCenter;
            }
        }
        else
        {
            // Idle random wandering across walkable floor tiles (never inside the Heart keep-out radius)
            float& WaitSec = UnitWanderWait.FindOrAdd(eid);
            FVector* WanderPtr = UnitWanderTargets.Find(eid);
            const bool bNeedTarget = (!WanderPtr) || (FVector::Dist2D(Cur, *WanderPtr) <= 28.0f);
            if (bNeedTarget)
            {
                WaitSec -= SimDelta;
                if (WaitSec <= 0.0f || !WanderPtr)
                {
                    WaitSec = FMath::FRandRange(2.0f, 5.0f);
                    const auto& Grid = Sim.grid();
                    FVector Chosen = HeartPos + FVector(245.0f, 0.0f, BaseZ);
                    for (int32 Try = 0; Try < 24; ++Try)
                    {
                        const int32 Rx = FMath::Clamp(Sim.genReport().heartCoord.x + FMath::RandRange(-8, 8), 1, Grid.width() - 2);
                        const int32 Ry = FMath::Clamp(Sim.genReport().heartCoord.y + FMath::RandRange(-8, 8), 1, Grid.height() - 2);
                        const devil::core::Material Rm = Grid.getMaterial(Rx, Ry);
                        if (Rm != devil::core::Material::Empty && Rm != devil::core::Material::FungalGround) continue;
                        const FVector Cand((Rx + 0.5f) * TileCm, (Ry + 0.5f) * TileCm, BaseZ);
                        if (FVector::Dist2D(Cand, HeartPos) < 245.0f) continue;
                        Chosen = Cand;
                        break;
                    }
                    UnitWanderTargets.Add(eid, Chosen);
                }
            }
            Target = UnitWanderTargets.FindRef(eid);
        }

        const FVector Delta = Target - Cur;
        const float Dist2D = Delta.Size2D();
        float NextX = Cur.X;
        float NextY = Cur.Y;
        const FRotator CurrentRot = Actor->GetActorRotation();
        float TargetYaw = CurrentRot.Yaw;
        bool bHasTargetYaw = false;

        // Authoritative DevilCore tile position
        const devil::core::TileCoord SimTile = Sim.workerTilePosition(eid);
        const FVector SimTarget((SimTile.x + 0.5f) * TileCm, (SimTile.y + 0.5f) * TileCm, BaseZ);
        const FVector SimDeltaVec = SimTarget - Cur;
        const float SimDist2D = SimDeltaVec.Size2D();

        if (Sim.doorAt(SimTile) != nullptr)
        {
            devil::core::TileCoord& LastDoor = UnitLastDoorTile.FindOrAdd(eid);
            if (LastDoor != SimTile)
            {
                LastDoor = SimTile;
                if (UGameInstance* DoorGI = GetGameInstance())
                {
                    if (UDungeonAudioSubsystem* Audio = DoorGI->GetSubsystem<UDungeonAudioSubsystem>())
                    {
                        Audio->PlaySfxAtLocation(TEXT("SFX_DOOR_OPEN_01"), Cur);
                    }
                }
            }
        }
        if (SimDist2D > 8.0f)
        {
            const bool bInWater = (Sim.grid().getMaterial(SimTile.x, SimTile.y) == devil::core::Material::WaterSeep);
            float MoveSpeed = SpeciesMoveSpeedCmPerSec(creature.species(), Job != nullptr);
            if (bInWater)
            {
                MoveSpeed *= 0.50f;
                float& SloshCd = UnitWaterSloshCooldown.FindOrAdd(eid);
                SloshCd -= SimDelta;
                if (SloshCd <= 0.0f)
                {
                    SloshCd = 0.65f;
                    if (UGameInstance* WaterGI = GetGameInstance())
                    {
                        if (UDungeonAudioSubsystem* Audio = WaterGI->GetSubsystem<UDungeonAudioSubsystem>())
                        {
                            Audio->PlaySfxAtLocation(FString::Printf(TEXT("SFX_WATER_SLOSH_0%d"), FMath::RandRange(1, 3)), Cur);
                        }
                    }
                }
            }
            const FVector Step = SimDeltaVec.GetSafeNormal2D() * FMath::Min(SimDist2D, MoveSpeed * SimDelta);
            NextX += Step.X;
            NextY += Step.Y;
            TargetYaw = SimDeltaVec.Rotation().Yaw + kForwardYawOffsetDeg;
            bHasTargetYaw = true;
        }
        else if (bWallJob)
        {
            FVector FaceDir = TileCenter - Cur;
            FaceDir.Z = 0.0f;
            if (!FaceDir.IsNearlyZero())
            {
                TargetYaw = FaceDir.Rotation().Yaw + kForwardYawOffsetDeg;
                bHasTargetYaw = true;
            }
        }

        const float NextYaw = bHasTargetYaw
            ? FMath::RInterpTo(CurrentRot, FRotator(0.0f, TargetYaw, 0.0f), SimDelta, 10.0f).Yaw
            : CurrentRot.Yaw;

        // Enforce Dungeon Heart keep-out radius so minions clear the r=220 cm dais
        const FVector FromHeart(NextX - HeartPos.X, NextY - HeartPos.Y, 0.0f);
        const float HeartDist = FromHeart.Size2D();
        if (HeartDist < 235.0f)
        {
            const FVector PushDir = (HeartDist > 1.0f) ? (FromHeart / HeartDist) : FVector(1.0f, 0.0f, 0.0f);
            NextX = HeartPos.X + PushDir.X * 235.0f;
            NextY = HeartPos.Y + PushDir.Y * 235.0f;
        }

        float NextZ = BaseZ;
        if (Job && Job->kind == devil::core::JobKind::Claim && Dist2D <= 24.0f)
        {
            NextZ = BaseZ + FMath::Abs(FMath::Sin(static_cast<float>(Sim.simTimeSeconds()) * 10.0f)) * 10.0f;
        }
        bool bEmerging = false;
        if (float* EmergeRem = UnitEmergenceTimers.Find(eid))
        {
            *EmergeRem -= SimDelta;
            if (*EmergeRem > 0.0f)
            {
                bEmerging = true;
                const float EmergeAlpha = FMath::Clamp(1.0f - (*EmergeRem / 0.60f), 0.0f, 1.0f);
                const float RiseAlpha = FMath::InterpEaseOut(0.0f, 1.0f, EmergeAlpha, 2.2f);
                NextZ = FMath::Lerp(BaseZ - 130.0f, BaseZ, RiseAlpha);
            }
            else
            {
                UnitEmergenceTimers.Remove(eid);
            }
        }

        const float ActualDistMoved2D = FVector2D::Distance(FVector2D(Cur.X, Cur.Y), FVector2D(NextX, NextY));
        const float ActualSpeedCmPerSec = (SimDelta > 0.0001f) ? (ActualDistMoved2D / SimDelta) : 0.0f;

        Actor->SetActorLocationAndRotation(FVector(NextX, NextY, NextZ), FRotator(0.0f, NextYaw, 0.0f));

        const bool bCombatDefender = CatalogEntry ? CatalogEntry->bCombatDefender : false;
        const float DistToHeart2D = FVector::Dist2D(Cur, HeartPos);

        EUnitAnimState DesiredAnim = EUnitAnimState::Idle;
        // Combat animation state machine (COMBAT_ANIMATION_BRIEF.md; damage remains authoritative in DevilCore)
        FUnitCombatAnimRuntime& CombatRT = UnitCombatAnimRuntime.FindOrAdd(eid);
        const int32 CurHP = static_cast<int32>(creature.stats().hp);
        if (CombatRT.LastObservedHP >= 0 && CurHP < CombatRT.LastObservedHP)
        {
            const int32 DeltaHP = CombatRT.LastObservedHP - CurHP;
            CombatRT.Phase = !creature.isAlive()
                ? ECombatAnimPhase::Death
                : (DeltaHP >= 15 ? ECombatAnimPhase::Stagger : ECombatAnimPhase::HitReact);
            CombatRT.PhaseTimer = 0.0f;
            CombatRT.bContactMarkerFired = false;
        }
        CombatRT.LastObservedHP = CurHP;

        if (DesiredAnim == EUnitAnimState::Dig)
        {
            float& DigCd = UnitDigSfxCooldown.FindOrAdd(eid);
            DigCd -= SimDelta;
            if (DigCd <= 0.0f)
            {
                DigCd = 0.65f;
                if (UGameInstance* DigGI = GetGameInstance())
                {
                    if (UDungeonAudioSubsystem* Audio = DigGI->GetSubsystem<UDungeonAudioSubsystem>())
                    {
                        Audio->PlaySfxAtLocation(FString::Printf(TEXT("SFX_DIG_STRIKE_0%d"), FMath::RandRange(1, 4)), Cur);
                    }
                }
            }
        }
        else if (DesiredAnim == EUnitAnimState::Attack)
        {
            float& AtkCd = UnitCombatSfxCooldown.FindOrAdd(eid);
            AtkCd -= SimDelta;
            if (AtkCd <= 0.0f)
            {
                AtkCd = 0.75f;
                if (UGameInstance* AtkGI = GetGameInstance())
                {
                    if (UDungeonAudioSubsystem* Audio = AtkGI->GetSubsystem<UDungeonAudioSubsystem>())
                    {
                        Audio->PlaySfxAtLocation(FString::Printf(TEXT("SFX_COMBAT_HIT_0%d"), FMath::RandRange(1, 3)), Cur);
                    }
                }
            }
        }

        const bool bIsRangedOrCaster =
            creature.species() == devil::core::SpeciesId::CinderArbalest ||
            creature.species() == devil::core::SpeciesId::AshMarshal ||
            creature.species() == devil::core::SpeciesId::PyreExecutioner ||
            creature.species() == devil::core::SpeciesId::GlyphScribe ||
            creature.species() == devil::core::SpeciesId::BlightAlchemist ||
            creature.species() == devil::core::SpeciesId::VeilWeaver ||
            creature.species() == devil::core::SpeciesId::OmenSeer;

        if (!creature.isAlive())
        {
            CombatRT.Phase = ECombatAnimPhase::Death;
            CombatRT.PhaseTimer += SimDelta;
            DesiredAnim = EUnitAnimState::Idle;
        }
        else if (CombatRT.Phase == ECombatAnimPhase::HitReact || CombatRT.Phase == ECombatAnimPhase::Stagger)
        {
            CombatRT.PhaseTimer += SimDelta;
            const float Dur = (CombatRT.Phase == ECombatAnimPhase::Stagger) ? 0.60f : 0.25f;
            if (CombatRT.PhaseTimer >= Dur)
            {
                CombatRT.Phase = bCombatActive ? ECombatAnimPhase::ReadyStance : ECombatAnimPhase::ReturnToIdle;
                CombatRT.PhaseTimer = 0.0f;
            }
            DesiredAnim = EUnitAnimState::Idle;
        }
        else if (bCombatActive &&
            (((Job == nullptr || Job->kind == devil::core::JobKind::Guard) && Dist2D <= 32.0f) ||
             (bCombatDefender && DistToHeart2D <= 450.0f)))
        {
            CombatRT.PhaseTimer += SimDelta;
            switch (CombatRT.Phase)
            {
                case ECombatAnimPhase::None:
                case ECombatAnimPhase::ReturnToIdle:
                    CombatRT.Phase = ECombatAnimPhase::Alert;
                    CombatRT.PhaseTimer = 0.0f;
                    break;
                case ECombatAnimPhase::Alert:
                    if (CombatRT.PhaseTimer >= 0.25f) { CombatRT.Phase = ECombatAnimPhase::ReadyStance; CombatRT.PhaseTimer = 0.0f; }
                    break;
                case ECombatAnimPhase::ReadyStance:
                    if (CombatRT.PhaseTimer >= 0.30f)
                    {
                        CombatRT.Phase = bIsRangedOrCaster ? ECombatAnimPhase::RangedAim : ECombatAnimPhase::MeleeWindUp;
                        CombatRT.PhaseTimer = 0.0f;
                        CombatRT.bContactMarkerFired = false;
                    }
                    break;
                case ECombatAnimPhase::MeleeWindUp:
                    if (CombatRT.PhaseTimer >= 0.30f) { CombatRT.Phase = ECombatAnimPhase::MeleeContact; CombatRT.PhaseTimer = 0.0f; }
                    break;
                case ECombatAnimPhase::MeleeContact:
                    CombatRT.bContactMarkerFired = true;
                    if (CombatRT.PhaseTimer >= 0.10f) { CombatRT.Phase = ECombatAnimPhase::MeleeRecovery; CombatRT.PhaseTimer = 0.0f; }
                    break;
                case ECombatAnimPhase::MeleeRecovery:
                    if (CombatRT.PhaseTimer >= 0.35f) { CombatRT.Phase = ECombatAnimPhase::ReadyStance; CombatRT.PhaseTimer = 0.0f; }
                    break;
                case ECombatAnimPhase::RangedAim:
                    if (CombatRT.PhaseTimer >= 0.35f) { CombatRT.Phase = ECombatAnimPhase::RangedRelease; CombatRT.PhaseTimer = 0.0f; }
                    break;
                case ECombatAnimPhase::RangedRelease:
                    CombatRT.bContactMarkerFired = true;
                    if (CombatRT.PhaseTimer >= 0.10f) { CombatRT.Phase = ECombatAnimPhase::RangedReload; CombatRT.PhaseTimer = 0.0f; }
                    break;
                case ECombatAnimPhase::RangedReload:
                    if (CombatRT.PhaseTimer >= 0.65f) { CombatRT.Phase = ECombatAnimPhase::ReadyStance; CombatRT.PhaseTimer = 0.0f; }
                    break;
                default:
                    CombatRT.Phase = ECombatAnimPhase::ReadyStance;
                    CombatRT.PhaseTimer = 0.0f;
                    break;
            }
            DesiredAnim = (CombatRT.Phase == ECombatAnimPhase::MeleeWindUp ||
                           CombatRT.Phase == ECombatAnimPhase::MeleeContact ||
                           CombatRT.Phase == ECombatAnimPhase::MeleeRecovery ||
                           CombatRT.Phase == ECombatAnimPhase::RangedAim ||
                           CombatRT.Phase == ECombatAnimPhase::RangedRelease)
                ? EUnitAnimState::Attack
                : EUnitAnimState::Idle;
        }
        else if (bEmerging)
        {
            DesiredAnim = EUnitAnimState::Celebrate;
        }
        else if (ActualSpeedCmPerSec > 18.0f)
        {
            CombatRT.Phase = bCombatActive ? ECombatAnimPhase::Approach : ECombatAnimPhase::None;
            CombatRT.PhaseTimer = 0.0f;
            DesiredAnim = EUnitAnimState::Walk;
        }
        else if (CombatRT.Phase != ECombatAnimPhase::None && !bCombatActive)
        {
            CombatRT.Phase = ECombatAnimPhase::ReturnToIdle;
            CombatRT.PhaseTimer += SimDelta;
            if (CombatRT.PhaseTimer >= 0.30f)
            {
                CombatRT.Phase = ECombatAnimPhase::None;
                CombatRT.PhaseTimer = 0.0f;
            }
        }
        else if (Job != nullptr &&
                 (Job->kind == devil::core::JobKind::Dig ||
                  Job->kind == devil::core::JobKind::Fortify ||
                  Job->kind == devil::core::JobKind::Haul))
        {
            DesiredAnim = EUnitAnimState::Dig;
        }
        else if (Job != nullptr && Job->kind == devil::core::JobKind::Claim && Dist2D <= 24.0f)
        {
            DesiredAnim = EUnitAnimState::Celebrate;
        }
        else
        {
            DesiredAnim = EUnitAnimState::Idle;
        }

        EUnitAnimState& PrevAnim = UnitAnimStates.FindOrAdd(eid);
        if (DesiredAnim != PrevAnim)
        {
            if (UAnimSequence* Seq = LoadUnitAnim(creature.species(), DesiredAnim))
            {
                SkelComp->SetAnimationMode(EAnimationMode::AnimationSingleNode);
                SkelComp->PlayAnimation(Seq, true);
            }
            PrevAnim = DesiredAnim;
        }
        if (DesiredAnim == EUnitAnimState::Walk)
        {
            SkelComp->SetPlayRate(FMath::Clamp(ActualSpeedCmPerSec / 115.0f, 0.70f, 2.60f));
        }
        else
        {
            SkelComp->SetPlayRate(1.0f);
        }
    }
    // Sync 3D rigged actors for SpatialEnemies using approved ENEMY_* skeletal meshes & animations
    TSet<uint64> LiveEnemyIds;
    for (const auto& Enemy : Sim.spatialEnemies())
    {
        if (Enemy.hp <= 0) continue;
        LiveEnemyIds.Add(Enemy.id);
        if (!SpatialEnemyActors.Contains(Enemy.id))
        {
            const TCHAR* EnemyFolder = EnemyCharacterFolder(Enemy.role);
            if (USkeletalMesh* EnemyMesh = LoadCastSkeletalMesh(EnemyFolder))
            {
                const FBox EBounds = EnemyMesh->GetBounds().GetBox();
                const float BaseZ = -EBounds.Min.Z;
                const FVector EnemyPos((Enemy.tile.x + 0.5f) * TileCm, (Enemy.tile.y + 0.5f) * TileCm, BaseZ);
                if (ASkeletalMeshActor* EnemyActor = World->SpawnActor<ASkeletalMeshActor>(EnemyPos, FRotator(0.0f, kForwardYawOffsetDeg, 0.0f)))
                {
                    if (USkeletalMeshComponent* Comp = EnemyActor->GetSkeletalMeshComponent())
                    {
                        Comp->SetMobility(EComponentMobility::Movable);
                        Comp->SetSkeletalMesh(EnemyMesh);
                        Comp->SetLightingChannels(true, true, false);
                        Comp->SetCastShadow(true);
                        Comp->bCastDynamicShadow = true;
                        Comp->SetAnimationMode(EAnimationMode::AnimationSingleNode);
                        if (UAnimSequence* IdleSeq = LoadCastAnim(EnemyFolder, EUnitAnimState::Idle))
                        {
                            Comp->PlayAnimation(IdleSeq, true);
                        }
                    }
                    SpatialEnemyActors.Add(Enemy.id, EnemyActor);
                }
            }
        }
    }
    TArray<uint64> DeadEnemies;
    for (auto& Pair : SpatialEnemyActors)
    {
        if (!LiveEnemyIds.Contains(Pair.Key))
        {
            if (IsValid(Pair.Value)) Pair.Value->Destroy();
            DeadEnemies.Add(Pair.Key);
        }
    }
    for (uint64 Eid : DeadEnemies) SpatialEnemyActors.Remove(Eid);

    // Sync 3D rigged actor for active campaign milestone boss (BOSS_10_BELLBACK .. BOSS_100_HOLLOW_SOVEREIGN / DEVIL_OVERLORD)
    const auto& Boss = Sim.bossEncounter();
    if (Boss.missionNumber > 0 && Boss.state != devil::core::BossEncounterState::Defeated)
    {
        if (!IsValid(ActiveBossActor))
        {
            const TCHAR* BossFolder = BossCharacterFolder(Boss.missionNumber);
            if (USkeletalMesh* BossMesh = LoadCastSkeletalMesh(BossFolder))
            {
                const FBox BBounds = BossMesh->GetBounds().GetBox();
                const float BaseZ = -BBounds.Min.Z;
                const float Cx = (Boss.bossTile.x + 0.5f) * TileCm;
                const float Cy = (Boss.bossTile.y + 0.5f) * TileCm;
                ActiveBossActor = World->SpawnActor<ASkeletalMeshActor>(FVector(Cx, Cy, BaseZ), FRotator(0.0f, kForwardYawOffsetDeg, 0.0f));
                if (ActiveBossActor && ActiveBossActor->GetSkeletalMeshComponent())
                {
                    USkeletalMeshComponent* BossComp = ActiveBossActor->GetSkeletalMeshComponent();
                    BossComp->SetMobility(EComponentMobility::Movable);
                    BossComp->SetSkeletalMesh(BossMesh);
                    BossComp->SetLightingChannels(true, true, false);
                    BossComp->SetCastShadow(true);
                    BossComp->bCastDynamicShadow = true;
                    BossComp->SetAnimationMode(EAnimationMode::AnimationSingleNode);
                    if (UAnimSequence* BossIdle = LoadCastAnim(BossFolder, EUnitAnimState::Idle))
                    {
                        BossComp->PlayAnimation(BossIdle, true);
                    }
                }
            }
        }
        else if (IsValid(ActiveBossActor))
        {
            const FVector CurBossPos = ActiveBossActor->GetActorLocation();
            const FVector TargetBossPos((Boss.bossTile.x + 0.5f) * TileCm, (Boss.bossTile.y + 0.5f) * TileCm, CurBossPos.Z);
            if (FVector::DistSquared2D(CurBossPos, TargetBossPos) > 16.0f)
            {
                const FVector NextBossPos = FMath::VInterpConstantTo(CurBossPos, TargetBossPos, SimDelta, 240.0f);
                ActiveBossActor->SetActorLocation(NextBossPos);
            }
        }
    }
    else if (IsValid(ActiveBossActor))
    {
        ActiveBossActor->Destroy();
        ActiveBossActor = nullptr;
    }
}

void ADungeonPlayerController::DestroyGalleryChamber()
{
    for (AActor* Actor : GallerySceneActors)
    {
        if (IsValid(Actor))
        {
            Actor->Destroy();
        }
    }
    GallerySceneActors.Reset();
    GalleryFlickerLights.Reset();
}

void ADungeonPlayerController::EnsureGalleryChamberSpawned(UWorld* World, const FVector& StageOrigin)
{
    if (!World) return;
    if (GallerySceneActors.Num() > 0 && IsValid(GallerySceneActors[0]))
    {
        return;
    }
    for (AActor* LightActor : GalleryHeroLights)
    {
        if (IsValid(LightActor)) LightActor->Destroy();
    }
    GalleryHeroLights.Reset();
    if (bGalleryFogSaved)
    {
        if (AExponentialHeightFog* FogActor = SavedGalleryFogActor.Get())
        {
            FogActor->SetActorLocation(SavedFogLocation);
            if (UExponentialHeightFogComponent* FogComp = FogActor->GetComponent())
            {
                FogComp->SetFogDensity(SavedFogDensity);
                FogComp->SetFogHeightFalloff(SavedFogFalloff);
                FogComp->SetStartDistance(SavedFogStartDist);
                FogComp->SetFogMaxOpacity(SavedFogMaxOpacity);
                FogComp->SetVolumetricFogDistance(SavedVolumetricDist);
                FogComp->SetVolumetricFogExtinctionScale(SavedVolumetricExtinction);
                FogComp->SetVolumetricFogScatteringDistribution(SavedVolumetricScattering);
                FogComp->SetFogInscatteringColor(SavedFogInscatter);
                FogComp->SetVolumetricFogAlbedo(SavedVolumetricAlbedo);
            }
        }
        bGalleryFogSaved = false;
    }
    if (GEngine && GetWorld())
    {
        GEngine->Exec(GetWorld(), TEXT("r.ScreenPercentage 100"));
        GEngine->Exec(GetWorld(), TEXT("r.MipMapLODBias 0"));
        GEngine->Exec(GetWorld(), TEXT("r.Tonemapper.Sharpen 0"));
        GEngine->Exec(GetWorld(), TEXT("r.VolumetricFog.GridPixelSize 8"));
    }
    DestroyGalleryChamber();

    UStaticMesh* CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
    UStaticMesh* SphereMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    UStaticMesh* SanctumMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/DevilApproaches/Meshes/Gothic/ENV_GALLERY_SANCTUM/ENV_GALLERY_SANCTUM/StaticMeshes/ENV_GALLERY_SANCTUM.ENV_GALLERY_SANCTUM"));
    UStaticMesh* DaisMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/DevilApproaches/Meshes/Gothic/ENV_GALLERY_DAIS/ENV_GALLERY_DAIS/StaticMeshes/ENV_GALLERY_DAIS.ENV_GALLERY_DAIS"));
    UStaticMesh* PillarMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/DevilApproaches/Meshes/ENV_BASALT_PILLAR_01/ENV_BASALT_PILLAR_01/StaticMeshes/ENV_BASALT_PILLAR_01.ENV_BASALT_PILLAR_01"));
    UStaticMesh* BrazierMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/DevilApproaches/Meshes/PROP_GATE_COLOSSUS_BRAZIER_01/PROP_GATE_COLOSSUS_BRAZIER_01/StaticMeshes/PROP_GATE_COLOSSUS_BRAZIER_01.PROP_GATE_COLOSSUS_BRAZIER_01"));

    UMaterialInterface* FloorMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/DevilApproaches/Materials/M_Floor_Claimed.M_Floor_Claimed"));
    UMaterialInterface* WallBasaltMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/DevilApproaches/Materials/M_Wall_Basalt.M_Wall_Basalt"));
    UMaterialInterface* WallFortMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/DevilApproaches/Materials/M_Wall_Fortified.M_Wall_Fortified"));
    UMaterialInterface* IronMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/DevilApproaches/Meshes/Gothic/ENV_WALL_FORTIFIED/ENV_WALL_FORTIFIED/Materials/M_Fortified_Iron.M_Fortified_Iron"));
    UMaterialInterface* EmberMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/DevilApproaches/Materials/M_Heart_Veined.M_Heart_Veined"));
    UMaterialInterface* RuneMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/DevilApproaches/Materials/M_BloodChannel_Flow.M_BloodChannel_Flow"));
    UMaterialInterface* SmokeMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/DevilApproaches/Materials/M_Gallery_VolumetricSmoke.M_Gallery_VolumetricSmoke"));

    // 1. 1:1 Tiled Gothic Flagstone Floor Grid (10x10 tiles @ 200x200 cm, zero UV stretching)
    if (CubeMesh)
    {
        for (int32 gx = -4; gx <= 5; ++gx)
        {
            for (int32 gy = -5; gy <= 4; ++gy)
            {
                const FVector TileLoc = StageOrigin + FVector(gx * 200.0f, gy * 200.0f + 100.0f, -20.0f);
                if (AStaticMeshActor* Tile = World->SpawnActor<AStaticMeshActor>(TileLoc, FRotator::ZeroRotator))
                {
                    if (UStaticMeshComponent* Comp = Tile->GetStaticMeshComponent())
                    {
                        Comp->SetMobility(EComponentMobility::Movable);
                        Comp->SetStaticMesh(CubeMesh);
                        Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                        Comp->SetCastShadow(false);
                        if (FloorMat) Comp->SetMaterial(0, FloorMat);
                    }
                    Tile->SetActorScale3D(FVector(2.0f, 2.0f, 0.4f));
                    GallerySceneActors.Add(Tile);
                }
            }
        }
    }

    auto ApplySanctumMaterials = [&](UStaticMeshComponent* Comp)
    {
        if (!Comp) return;
        const TArray<FName> Slots = Comp->GetMaterialSlotNames();
        for (int32 i = 0; i < Slots.Num(); ++i)
        {
            const FString S = Slots[i].ToString();
            if (S.Contains(TEXT("DarkStone"), ESearchCase::IgnoreCase) && WallBasaltMat) Comp->SetMaterial(i, WallBasaltMat);
            else if (S.Contains(TEXT("TrimStone"), ESearchCase::IgnoreCase) && WallFortMat) Comp->SetMaterial(i, WallFortMat);
            else if (S.Contains(TEXT("WroughtIron"), ESearchCase::IgnoreCase) && IronMat) Comp->SetMaterial(i, IronMat);
            else if (S.Contains(TEXT("EmberGlow"), ESearchCase::IgnoreCase) && EmberMat) Comp->SetMaterial(i, EmberMat);
            else if (S.Contains(TEXT("RuneInlay"), ESearchCase::IgnoreCase) && RuneMat) Comp->SetMaterial(i, RuneMat);
        }
    };

    // 2. Sculpted Gothic Cathedral Sanctum & 3-Tier Octagonal Rune Dais
    for (UStaticMesh* Mesh : { SanctumMesh, DaisMesh })
    {
        if (!Mesh) continue;
        if (AStaticMeshActor* Actor = World->SpawnActor<AStaticMeshActor>(StageOrigin, FRotator::ZeroRotator))
        {
            if (UStaticMeshComponent* Comp = Actor->GetStaticMeshComponent())
            {
                Comp->SetMobility(EComponentMobility::Movable);
                Comp->SetStaticMesh(Mesh);
                Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Comp->SetCastShadow(false);
                ApplySanctumMaterials(Comp);
            }
            GallerySceneActors.Add(Actor);
        }
    }

    auto SpawnNormalized = [&](UStaticMesh* Mesh, const FVector& GroundPos, float TargetHeightCm, float YawDeg)
    {
        if (!Mesh) return;
        const FBox Bounds = Mesh->GetBounds().GetBox();
        const float RawH = FMath::Max(Bounds.GetSize().Z, 1.0f);
        const float Scale = TargetHeightCm / RawH;
        const float ZOffset = -Bounds.Min.Z * Scale;
        if (AStaticMeshActor* Actor = World->SpawnActor<AStaticMeshActor>(GroundPos + FVector(0.0f, 0.0f, ZOffset), FRotator(0.0f, YawDeg, 0.0f)))
        {
            if (UStaticMeshComponent* Comp = Actor->GetStaticMeshComponent())
            {
                Comp->SetMobility(EComponentMobility::Movable);
                Comp->SetStaticMesh(Mesh);
                Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Comp->SetCastShadow(false);
            }
            Actor->SetActorScale3D(FVector(Scale));
            GallerySceneActors.Add(Actor);
        }
    };

    // 3. Hero Flanking Pillars & Burning Ember Braziers
    SpawnNormalized(PillarMesh, StageOrigin + FVector(300.0f, -235.0f, 0.0f), 480.0f, 0.0f);
    SpawnNormalized(PillarMesh, StageOrigin + FVector(300.0f,  235.0f, 0.0f), 480.0f, 180.0f);
    SpawnNormalized(PillarMesh, StageOrigin + FVector(210.0f, -530.0f, 0.0f), 480.0f, 0.0f);
    SpawnNormalized(PillarMesh, StageOrigin + FVector(210.0f,  530.0f, 0.0f), 480.0f, 180.0f);

    const FVector BrazierPos[4] = {
        StageOrigin + FVector(225.0f, -190.0f, 0.0f),
        StageOrigin + FVector(225.0f,  190.0f, 0.0f),
        StageOrigin + FVector(285.0f, -430.0f, 0.0f),
        StageOrigin + FVector(285.0f,  430.0f, 0.0f),
    };
    for (int32 i = 0; i < 4; ++i)
    {
        SpawnNormalized(BrazierMesh, BrazierPos[i], 115.0f, (i % 2 == 0) ? 0.0f : 45.0f);
        if (SphereMesh)
        {
            if (AStaticMeshActor* Coals = World->SpawnActor<AStaticMeshActor>(BrazierPos[i] + FVector(0.0f, 0.0f, 96.0f), FRotator::ZeroRotator))
            {
                if (UStaticMeshComponent* Comp = Coals->GetStaticMeshComponent())
                {
                    Comp->SetMobility(EComponentMobility::Movable);
                    Comp->SetStaticMesh(SphereMesh);
                    Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                    Comp->SetCastShadow(false);
                    if (EmberMat) Comp->SetMaterial(0, EmberMat);
                }
                Coals->SetActorScale3D(FVector(0.58f, 0.58f, 0.22f));
                GallerySceneActors.Add(Coals);
            }
        }
    }

    auto SpawnGalleryLight = [&](const FVector& Loc, const FLinearColor& Color, float Intensity, float Radius, float VolScatter = 1.0f, bool bFlicker = false)
    {
        if (APointLight* Light = World->SpawnActor<APointLight>(Loc, FRotator::ZeroRotator))
        {
            if (UPointLightComponent* Comp = Cast<UPointLightComponent>(Light->GetLightComponent()))
            {
                Comp->SetMobility(EComponentMobility::Movable);
                Comp->SetIntensityUnits(ELightUnits::Unitless);
                Comp->SetIntensity(Intensity);
                Comp->SetAttenuationRadius(Radius);
                Comp->SetLightColor(Color);
                Comp->SetVolumetricScatteringIntensity(VolScatter);
                Comp->SetCastShadows(false);
                Comp->SetCastVolumetricShadow(false);
                Comp->LightingChannels.bChannel0 = true;
                Comp->LightingChannels.bChannel1 = true;
                if (bFlicker) GalleryFlickerLights.Add(Comp);
            }
            GallerySceneActors.Add(Light);
        }
    };

    // 4. Moody Cathedral Background + Rose-Window Backlight + Flickering Braziers
    SpawnGalleryLight(StageOrigin + FVector( 535.0f,    0.0f, 340.0f), FLinearColor(1.00f, 0.26f, 0.07f), 24000.0f, 1500.0f, 10.0f);
    SpawnGalleryLight(StageOrigin + FVector( 100.0f, -240.0f, 520.0f), FLinearColor(0.38f, 0.52f, 0.82f),  5500.0f, 1500.0f,  2.5f);
    for (int32 i = 0; i < 4; ++i)
    {
        SpawnGalleryLight(BrazierPos[i] + FVector(0.0f, 0.0f, 130.0f), FLinearColor(1.00f, 0.40f, 0.10f), (i < 2) ? 7500.0f : 6000.0f, 900.0f, 9.0f, true);
    }

    // 5. Relocate world ExponentialHeightFog into the Gallery chamber (minimal uniform haze, strong local 3D smoke)
    if (!bGalleryFogSaved)
    {
        if (AExponentialHeightFog* FogActor = Cast<AExponentialHeightFog>(UGameplayStatics::GetActorOfClass(World, AExponentialHeightFog::StaticClass())))
        {
            if (UExponentialHeightFogComponent* FogComp = FogActor->GetComponent())
            {
                SavedGalleryFogActor = FogActor;
                SavedFogLocation = FogActor->GetActorLocation();
                SavedFogDensity = FogComp->FogDensity;
                SavedFogFalloff = FogComp->FogHeightFalloff;
                SavedFogStartDist = FogComp->StartDistance;
                SavedFogMaxOpacity = FogComp->FogMaxOpacity;
                SavedVolumetricDist = FogComp->VolumetricFogDistance;
                SavedVolumetricExtinction = FogComp->VolumetricFogExtinctionScale;
                SavedVolumetricScattering = FogComp->VolumetricFogScatteringDistribution;
                SavedFogInscatter = FogComp->FogInscatteringLuminance;
                SavedVolumetricAlbedo = FogComp->VolumetricFogAlbedo;
                bGalleryFogSaved = true;

                FogActor->SetActorLocation(StageOrigin + FVector(0.0f, 0.0f, 100.0f));
                FogComp->SetFogDensity(0.008f);
                FogComp->SetFogHeightFalloff(0.35f);
                FogComp->SetFogInscatteringColor(FLinearColor(0.06f, 0.05f, 0.07f, 1.0f));
                FogComp->SetStartDistance(0.0f);
                FogComp->SetFogMaxOpacity(0.50f);
                FogComp->bEnableVolumetricFog = true;
                FogComp->SetVolumetricFogStartDistance(0.0f);
                FogComp->SetVolumetricFogScatteringDistribution(0.55f);
                FogComp->SetVolumetricFogExtinctionScale(1.6f);
                FogComp->SetVolumetricFogDistance(2800.0f);
                FogComp->SetVolumetricFogAlbedo(FColor(205, 195, 190));
            }
        }
    }

    // 6. Spawn 8 local 3D volumetric smoke plumes (brazier plumes, rose-window backdrop clouds, dais ground mist)
    if (CubeMesh && SmokeMat)
    {
        auto SpawnSmokeVolume = [&](const FVector& Loc, const FVector& Scale, float Density)
        {
            if (AStaticMeshActor* Vol = World->SpawnActor<AStaticMeshActor>(Loc, FRotator::ZeroRotator))
            {
                if (UStaticMeshComponent* Comp = Vol->GetStaticMeshComponent())
                {
                    Comp->SetMobility(EComponentMobility::Movable);
                    Comp->SetStaticMesh(CubeMesh);
                    Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                    Comp->SetCastShadow(false);
                    if (UMaterialInstanceDynamic* Dyn = UMaterialInstanceDynamic::Create(SmokeMat, Vol))
                    {
                        Dyn->SetScalarParameterValue(TEXT("SmokeDensity"), Density);
                        Comp->SetMaterial(0, Dyn);
                    }
                }
                Vol->SetActorScale3D(Scale);
                GallerySceneActors.Add(Vol);
            }
        };

        for (int32 i = 0; i < 4; ++i)
        {
            SpawnSmokeVolume(BrazierPos[i] + FVector(0.0f, 0.0f, 185.0f), FVector(2.1f, 2.1f, 3.0f), 0.065f);
        }
        SpawnSmokeVolume(StageOrigin + FVector(285.0f, -135.0f, 200.0f), FVector(3.8f, 4.0f, 3.8f), 0.055f);
        SpawnSmokeVolume(StageOrigin + FVector(285.0f,  135.0f, 220.0f), FVector(3.8f, 4.0f, 3.8f), 0.055f);
        SpawnSmokeVolume(StageOrigin + FVector( 45.0f, -270.0f,  80.0f), FVector(4.4f, 3.8f, 1.8f), 0.060f);
        SpawnSmokeVolume(StageOrigin + FVector( 45.0f,  270.0f,  80.0f), FVector(4.4f, 3.8f, 1.8f), 0.060f);
    }
}

void ADungeonPlayerController::OpenGalleryStage(const FString& CharacterFolder, bool bIsBoss)
{
    UWorld* World = GetWorld();
    if (!World) return;

    GalleryCharFolder = CharacterFolder;
    bGalleryIsBoss = bIsBoss;
    GalleryAnimIndex = 0;
    GalleryAnimTimerSec = 0.0f;
    GallerySmokeElapsedSec = 0.0f;

    if (IsValid(GalleryPreviewActor))
    {
        GalleryPreviewActor->Destroy();
        GalleryPreviewActor = nullptr;
    }
    for (AActor* LightActor : GalleryHeroLights)
    {
        if (IsValid(LightActor)) LightActor->Destroy();
    }
    GalleryHeroLights.Reset();
    for (UStaticMeshComponent* Puff : GallerySmokePuffs)
    {
        if (IsValid(Puff)) Puff->DestroyComponent();
    }
    GallerySmokePuffs.Reset();
    if (IsValid(GalleryStageActor))
    {
        GalleryStageActor->Destroy();
        GalleryStageActor = nullptr;
        GalleryCaptureComp = nullptr;
    }

    // Hide starter crew while inspecting Gallery characters so nobody photobombs the foreground
    for (auto& Pair : UnitActors)
    {
        if (IsValid(Pair.Value))
        {
            Pair.Value->SetActorHiddenInGame(true);
        }
    }

    const FVector StageOrigin(0.0f, 0.0f, 6000.0f);
    EnsureGalleryChamberSpawned(World, StageOrigin);

    if (USkeletalMesh* Mesh = LoadCastSkeletalMesh(*CharacterFolder))
    {
        const FBox B = Mesh->GetBounds().GetBox();
        const float HeightCm = FMath::Max(100.0f, B.Max.Z - B.Min.Z);
        const float RadiusCm = FMath::Max(HeightCm * 0.5f, Mesh->GetBounds().SphereRadius);
        const float FitScale = 1.0f;
        const float ScaledH = HeightCm * FitScale;
        const float ScaledR = RadiusCm * FitScale;

        float HFovDeg = 90.0f;
        if (IsValid(StrategyCam) && StrategyCam->GetCameraComponent())
        {
            HFovDeg = FMath::Clamp(StrategyCam->GetCameraComponent()->FieldOfView, 45.0f, 110.0f);
        }
        const float TanHalfHFov = FMath::Tan(FMath::DegreesToRadians(HFovDeg * 0.5f));
        const float TanHalfVFov = TanHalfHFov * (9.0f / 16.0f);
        const float FitDist = FMath::Clamp(
            FMath::Max((ScaledH * 1.12f) / TanHalfVFov, (ScaledR * 1.45f) / TanHalfVFov),
            220.0f,
            900.0f);

        constexpr float kDaisTopZ = 24.0f;
        const FVector SpawnPos = StageOrigin + FVector(0.0f, 0.0f, kDaisTopZ - B.Min.Z * FitScale);
        const FVector CamPos = StageOrigin + FVector(-FitDist, 0.0f, kDaisTopZ + ScaledH * 0.50f);
        const FVector LookTarget = StageOrigin + FVector(0.0f, 0.0f, kDaisTopZ + ScaledH * 0.42f);

        if (IsValid(StrategyCam))
        {
            StrategyCam->SetActorLocationAndRotation(CamPos, (LookTarget - CamPos).Rotation());
        }

        GalleryYawDeg = (CamPos - SpawnPos).Rotation().Yaw + kForwardYawOffsetDeg;

        GalleryPreviewActor = World->SpawnActor<ASkeletalMeshActor>(SpawnPos, FRotator(0.0f, GalleryYawDeg, 0.0f));
        if (GalleryPreviewActor && GalleryPreviewActor->GetSkeletalMeshComponent())
        {
            GalleryPreviewActor->SetActorScale3D(FVector(FitScale));
            USkeletalMeshComponent* Comp = GalleryPreviewActor->GetSkeletalMeshComponent();
            Comp->SetMobility(EComponentMobility::Movable);
            Comp->SetSkeletalMesh(Mesh);
            Comp->SetLightingChannels(true, true, false);
            Comp->SetVisibility(true, true);
            Comp->SetHiddenInGame(false);
            Comp->SetCastShadow(true);
            Comp->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
            Comp->SetAnimationMode(EAnimationMode::AnimationSingleNode);

            // Force LOD0 + full 2K mip-0 textures + supersampled close-up clarity
            Comp->SetForcedLOD(1);
            Comp->StreamingDistanceMultiplier = 10.0f;
            for (UMaterialInterface* Mat : Comp->GetMaterials())
            {
                if (!Mat) continue;
                TArray<UTexture*> UsedTextures;
                Mat->GetUsedTextures(UsedTextures, EMaterialQualityLevel::High, true, GMaxRHIFeatureLevel, true);
                for (UTexture* Tex : UsedTextures)
                {
                    if (UTexture2D* Tex2D = Cast<UTexture2D>(Tex))
                    {
                        Tex2D->SetForceMipLevelsToBeResident(30.0f);
                    }
                }
            }
            if (GEngine)
            {
                GEngine->Exec(World, TEXT("r.ScreenPercentage 150"));
                GEngine->Exec(World, TEXT("r.MipMapLODBias -1.5"));
                GEngine->Exec(World, TEXT("r.Tonemapper.Sharpen 0.8"));
                GEngine->Exec(World, TEXT("r.VolumetricFog.GridPixelSize 4"));
            }

            // Bright Unitless softbox front key/fill + overhead volumetric spotlight + cool rear rim
            auto SpawnHeroSoftbox = [&](const FVector& Loc, const FLinearColor& Color, float Intensity, float Radius, float SrcRadius, float VolScatter)
            {
                if (APointLight* Light = World->SpawnActor<APointLight>(Loc, FRotator::ZeroRotator))
                {
                    if (UPointLightComponent* PComp = Cast<UPointLightComponent>(Light->GetLightComponent()))
                    {
                        PComp->SetMobility(EComponentMobility::Movable);
                        PComp->SetIntensityUnits(ELightUnits::Unitless);
                        PComp->SetIntensity(Intensity);
                        PComp->SetSourceRadius(SrcRadius);
                        PComp->SetAttenuationRadius(Radius);
                        PComp->SetLightColor(Color);
                        PComp->SetVolumetricScatteringIntensity(VolScatter);
                        PComp->SetCastShadows(false);
                        PComp->SetCastVolumetricShadow(false);
                        PComp->LightingChannels.bChannel0 = true;
                        PComp->LightingChannels.bChannel1 = true;
                    }
                    GalleryHeroLights.Add(Light);
                }
            };

            auto SpawnHeroSpot = [&](const FVector& Loc, const FVector& Target, const FLinearColor& Color, float Intensity, float Radius, float SrcRadius, float InnerDeg, float OuterDeg, float VolScatter)
            {
                if (ASpotLight* Spot = World->SpawnActor<ASpotLight>(Loc, (Target - Loc).Rotation()))
                {
                    if (USpotLightComponent* SComp = Cast<USpotLightComponent>(Spot->GetLightComponent()))
                    {
                        SComp->SetMobility(EComponentMobility::Movable);
                        SComp->SetIntensityUnits(ELightUnits::Unitless);
                        SComp->SetIntensity(Intensity);
                        SComp->SetSourceRadius(SrcRadius);
                        SComp->SetAttenuationRadius(Radius);
                        SComp->SetLightColor(Color);
                        SComp->SetInnerConeAngle(InnerDeg);
                        SComp->SetOuterConeAngle(OuterDeg);
                        SComp->SetVolumetricScatteringIntensity(VolScatter);
                        SComp->SetCastShadows(false);
                        SComp->SetCastVolumetricShadow(false);
                        SComp->LightingChannels.bChannel0 = true;
                        SComp->LightingChannels.bChannel1 = true;
                    }
                    GalleryHeroLights.Add(Spot);
                }
            };

            const FVector SpotTargetMid = StageOrigin + FVector(0.0f, 0.0f, kDaisTopZ + ScaledH * 0.50f);
            SpawnHeroSoftbox(StageOrigin + FVector(-200.0f, -195.0f, kDaisTopZ + ScaledH * 0.72f), FLinearColor(1.00f, 0.93f, 0.85f), 26000.0f, 950.0f, 45.0f, 0.0f);
            SpawnHeroSoftbox(StageOrigin + FVector(-215.0f,  195.0f, kDaisTopZ + ScaledH * 0.56f), FLinearColor(0.94f, 0.92f, 0.96f), 14000.0f, 900.0f, 50.0f, 0.0f);
            SpawnHeroSpot(StageOrigin + FVector(-85.0f,   0.0f, kDaisTopZ + ScaledH * 1.65f), SpotTargetMid, FLinearColor(1.00f, 0.95f, 0.88f), 42000.0f, 1200.0f, 25.0f, 20.0f, 38.0f, 4.5f);
            SpawnHeroSpot(StageOrigin + FVector(190.0f, 220.0f, kDaisTopZ + ScaledH * 1.25f), SpotTargetMid, FLinearColor(0.55f, 0.76f, 1.00f), 36000.0f, 1200.0f, 15.0f, 22.0f, 44.0f, 3.5f);
        }
    }

    CycleGalleryAnimation(0);
    PlayCharacterSfx(CharacterFolder);
}

void ADungeonPlayerController::CloseGalleryStage()
{
    for (auto& Pair : UnitActors)
    {
        if (IsValid(Pair.Value))
        {
            Pair.Value->SetActorHiddenInGame(false);
        }
    }
    if (IsValid(GalleryPreviewActor))
    {
        GalleryPreviewActor->Destroy();
        GalleryPreviewActor = nullptr;
    }
    for (AActor* LightActor : GalleryHeroLights)
    {
        if (IsValid(LightActor)) LightActor->Destroy();
    }
    GalleryHeroLights.Reset();
    for (UStaticMeshComponent* Puff : GallerySmokePuffs)
    {
        if (IsValid(Puff)) Puff->DestroyComponent();
    }
    GallerySmokePuffs.Reset();
    if (IsValid(GalleryStageActor))
    {
        GalleryStageActor->Destroy();
        GalleryStageActor = nullptr;
        GalleryCaptureComp = nullptr;
    }
    for (AActor* LightActor : GalleryHeroLights)
    {
        if (IsValid(LightActor)) LightActor->Destroy();
    }
    GalleryHeroLights.Reset();
    if (bGalleryFogSaved)
    {
        if (AExponentialHeightFog* FogActor = SavedGalleryFogActor.Get())
        {
            FogActor->SetActorLocation(SavedFogLocation);
            if (UExponentialHeightFogComponent* FogComp = FogActor->GetComponent())
            {
                FogComp->SetFogDensity(SavedFogDensity);
                FogComp->SetFogHeightFalloff(SavedFogFalloff);
                FogComp->SetStartDistance(SavedFogStartDist);
                FogComp->SetFogMaxOpacity(SavedFogMaxOpacity);
                FogComp->SetVolumetricFogDistance(SavedVolumetricDist);
                FogComp->SetVolumetricFogExtinctionScale(SavedVolumetricExtinction);
                FogComp->SetVolumetricFogScatteringDistribution(SavedVolumetricScattering);
                FogComp->SetFogInscatteringColor(SavedFogInscatter);
                FogComp->SetVolumetricFogAlbedo(SavedVolumetricAlbedo);
            }
        }
        bGalleryFogSaved = false;
    }
    if (GEngine && GetWorld())
    {
        GEngine->Exec(GetWorld(), TEXT("r.ScreenPercentage 100"));
        GEngine->Exec(GetWorld(), TEXT("r.MipMapLODBias 0"));
        GEngine->Exec(GetWorld(), TEXT("r.Tonemapper.Sharpen 0"));
        GEngine->Exec(GetWorld(), TEXT("r.VolumetricFog.GridPixelSize 8"));
    }
    DestroyGalleryChamber();
}

void ADungeonPlayerController::RotateGalleryCharacter(float DeltaYaw)
{
    GalleryYawDeg += DeltaYaw;
    if (IsValid(GalleryPreviewActor))
    {
        GalleryPreviewActor->SetActorRotation(FRotator(0.0f, GalleryYawDeg, 0.0f));
    }
}

void ADungeonPlayerController::CycleGalleryAnimation(int32 Dir)
{
    static const EUnitAnimState kStates[] = {
        EUnitAnimState::Idle,
        EUnitAnimState::Walk,
        EUnitAnimState::Dig,
        EUnitAnimState::Attack,
        EUnitAnimState::Celebrate
    };
    static const TCHAR* kLabels[] = {
        TEXT("Idle"), TEXT("Walk"), TEXT("Dig"), TEXT("Attack"), TEXT("Celebrate")
    };
    constexpr int32 kCount = 5;
    GalleryAnimIndex = (GalleryAnimIndex + Dir + kCount) % kCount;
    GalleryAnimTimerSec = 0.0f;

    if (IsValid(GalleryPreviewActor) && GalleryPreviewActor->GetSkeletalMeshComponent() && !GalleryCharFolder.IsEmpty())
    {
        USkeletalMeshComponent* Comp = GalleryPreviewActor->GetSkeletalMeshComponent();
        EUnitAnimState Chosen = kStates[GalleryAnimIndex];
        UAnimSequence* Seq = LoadCastAnim(*GalleryCharFolder, Chosen);
        if (!Seq)
        {
            Chosen = EUnitAnimState::Idle;
            Seq = LoadCastAnim(*GalleryCharFolder, Chosen);
        }
        if (Seq)
        {
            Comp->SetAnimationMode(EAnimationMode::AnimationSingleNode);
            Comp->PlayAnimation(Seq, true);
            Comp->SetPlayRate(1.0f);
        }
        GalleryAnimCaption = FString::Printf(TEXT("Animation: %s"), kLabels[GalleryAnimIndex]);
    }
}

void ADungeonPlayerController::TickGalleryStage(float DeltaTime)
{
    if (!IsValid(GalleryPreviewActor)) return;

    GalleryFlickerTimeSec += DeltaTime;
    for (int32 i = 0; i < GalleryFlickerLights.Num(); ++i)
    {
        if (UPointLightComponent* Light = GalleryFlickerLights[i].Get())
        {
            const float BaseIntensity = (i < 2) ? 7500.0f : 6000.0f;
            const float Flicker = 0.90f
                + 0.06f * FMath::Sin(GalleryFlickerTimeSec * 7.3f + i * 1.9f)
                + 0.04f * FMath::Cos(GalleryFlickerTimeSec * 13.7f + i * 3.1f);
            Light->SetIntensity(BaseIntensity * Flicker);
        }
    }

    GalleryAnimTimerSec += DeltaTime;
    if (GalleryAnimTimerSec >= 3.5f)
    {
        CycleGalleryAnimation(1);
    }

    if (bGalleryIsBoss && GallerySmokePuffs.Num() > 0)
    {
        GallerySmokeElapsedSec += DeltaTime;
        const float Alpha = FMath::Clamp(GallerySmokeElapsedSec / 3.5f, 0.0f, 1.0f);
        for (int32 i = 0; i < GallerySmokePuffs.Num(); ++i)
        {
            UStaticMeshComponent* Puff = GallerySmokePuffs[i];
            if (!IsValid(Puff)) continue;
            if (Alpha >= 1.0f)
            {
                Puff->SetVisibility(false);
            }
            else
            {
                const float Scale = 0.85f + Alpha * 1.45f;
                FVector Loc = Puff->GetRelativeLocation();
                Loc.Z += DeltaTime * 38.0f;
                Puff->SetRelativeLocation(Loc);
                Puff->SetRelativeScale3D(FVector(Scale * (1.0f - Alpha * 0.65f)));
            }
        }
    }
}

void ADungeonPlayerController::SyncHUDAndAudio(float DeltaTime)
{
    UGameInstance* GI = GetGameInstance();
    UDungeonSimSubsystem* SimSub = GI ? GI->GetSubsystem<UDungeonSimSubsystem>() : nullptr;
    if (!SimSub) return;

    auto& SimMut = SimSub->GetSim();
    const auto& Sim = SimMut;
    const auto& Obj = Sim.objectives();
    const int32 RaiderCount = static_cast<int32>(Sim.activeRaiders().size());
    const bool bRaidActiveNow = Sim.isWaveActive() || (RaiderCount > 0);
    const devil::core::CampaignOutcome Outcome = Sim.outcome();

    // Consume sinister attack alerts (Walls / Doors / Units / Heart / Dungeon under attack)
    const auto Alerts = SimMut.consumeAttackAlerts();
    for (const auto& Alert : Alerts)
    {
        const TCHAR* CueId = TEXT("SFX_VO_UNDER_ATTACK_DUNGEON");
        switch (Alert.kind)
        {
            case devil::core::AttackAlertKind::WallsUnderAttack: CueId = TEXT("SFX_VO_UNDER_ATTACK_WALLS"); break;
            case devil::core::AttackAlertKind::DoorsUnderAttack: CueId = TEXT("SFX_VO_UNDER_ATTACK_DOORS"); PlaySfx(TEXT("SFX_DOOR_HIT_01")); break;
            case devil::core::AttackAlertKind::UnitsUnderAttack: CueId = TEXT("SFX_VO_UNDER_ATTACK_UNITS"); break;
            case devil::core::AttackAlertKind::HeartUnderAttack: CueId = TEXT("SFX_VO_UNDER_ATTACK_HEART"); break;
            default:                                             CueId = TEXT("SFX_VO_UNDER_ATTACK_DUNGEON"); break;
        }
        PlaySfx(CueId);
        if (ADevilApproachesHUD* HAlert = Cast<ADevilApproachesHUD>(GetHUD()))
        {
            HAlert->ShowToast(UTF8_TO_TCHAR(Alert.message.c_str()), 5.5f);
        }
    }

    if (ADevilApproachesHUD* H = Cast<ADevilApproachesHUD>(GetHUD()))
    {
        FString ObjLine = FString::Printf(
            TEXT("Dig and claim %d/%d  |  Build rooms %d/%d  |  Recruit crew %d/%d  |  Survive waves %d/%d"),
            Obj.tilesExcavatedOrClaimed,
            devil::core::ObjectiveProgress::kDigClaimTarget,
            Obj.roomsBuilt,
            devil::core::ObjectiveProgress::kRoomsBuiltTarget,
            Obj.creaturesHired,
            devil::core::ObjectiveProgress::kCreaturesHiredTarget,
            Obj.raidWavesRepelled,
            devil::core::ObjectiveProgress::kWavesRepelledTarget);

        if (bRaidActiveNow)
        {
            ObjLine += FString::Printf(TEXT("  |  RAID ACTIVE (%d)"), RaiderCount);
        }
        else if (Outcome == devil::core::CampaignOutcome::Victory)
        {
            ObjLine = TEXT("VICTORY! Deephold secured. Press [Enter] to restart.");
        }
        else if (Outcome == devil::core::CampaignOutcome::Defeat)
        {
            ObjLine = TEXT("DEFEAT! Dungeon Heart fell. Press [Enter] to restart.");
        }
        H->SetObjectiveText(ObjLine);

        if (Outcome != LastOutcomeSeen)
        {
            if (Outcome == devil::core::CampaignOutcome::Victory)
            {
                H->SetFlowState(EHUDFlowState::Victory);
            }
            else if (Outcome == devil::core::CampaignOutcome::Defeat)
            {
                H->SetFlowState(EHUDFlowState::Defeat);
            }
            else
            {
                H->SetFlowState(EHUDFlowState::Playing);
            }
        }
    }

    if (bRaidActiveNow && !bWasRaidActive)
    {
        PlaySfx(TEXT("SFX_RAID_HORN_01"));
        BroadcastUnitMood(ECharacterMood::Warning, TEXT("Raid wave detected!"));
    }

    if (UDungeonAudioSubsystem* AudioSub = GI->GetSubsystem<UDungeonAudioSubsystem>())
    {
        if (!bMusicInitialized)
        {
            AudioSub->TransitionToMusicState(EDungeonMusicState::Calm);
            bMusicInitialized = true;
        }

        if (Outcome != LastOutcomeSeen)
        {
            if (Outcome == devil::core::CampaignOutcome::Victory)
            {
                AudioSub->TransitionToMusicState(EDungeonMusicState::Victory);
            }
            else if (Outcome == devil::core::CampaignOutcome::Defeat)
            {
                AudioSub->TransitionToMusicState(EDungeonMusicState::Defeat);
            }
            else
            {
                AudioSub->TransitionToMusicState(bRaidActiveNow ? EDungeonMusicState::Combat : EDungeonMusicState::Calm);
            }
        }
        else if (Outcome == devil::core::CampaignOutcome::InProgress && bRaidActiveNow != bWasRaidActive)
        {
            AudioSub->TransitionToMusicState(bRaidActiveNow ? EDungeonMusicState::Combat : EDungeonMusicState::Calm);
        }

        AudioSub->UpdateAudio(DeltaTime);
    }

    bWasRaidActive = bRaidActiveNow;
    LastOutcomeSeen = Outcome;
}

bool ADungeonPlayerController::GetUnitWorldLocation(uint64 UnitId, FVector& Location) const
{
    const ASkeletalMeshActor* Actor = UnitActors.FindRef(UnitId);
    if (!IsValid(Actor)) return false;
    Location = Actor->GetActorLocation();
    return true;
}

bool ADungeonPlayerController::GetHoverHighlightCenter(FVector& Center, int32& WallFaces) const
{
    return ChunkBuilder && ChunkBuilder->GetHoverReticleCenter(Center, WallFaces);
}

bool ADungeonPlayerController::IsInCreatureView() const
{
    return CreatureCamera && GetViewTarget() == CreatureCamera;
}

void ADungeonPlayerController::EnterCreatureView()
{
    UDungeonSimSubsystem* SimSub = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDungeonSimSubsystem>() : nullptr;
    ASkeletalMeshActor* Actor = UnitActors.FindRef(SelectedCrewId);
    if (!SimSub || !IsValid(Actor) || IsInCreatureView() || !StrategyCam) return;

    auto& Sim = SimSub->GetSim();
    const FVector Position = Actor->GetActorLocation();
    const auto Tile = Sim.grid().worldCmToTile(Position.X, Position.Y);
    if (!Sim.pathfinder().isWalkable(Tile.x, Tile.y))
    {
        Toast(TEXT("Choose crew standing on walkable floor."));
        return;
    }
    if (!CreatureCamera)
    {
        CreatureCamera = GetWorld()->SpawnActor<ACameraActor>();
        if (!CreatureCamera) return;
        CreatureCamera->GetCameraComponent()->SetFieldOfView(88.0f);
    }
    if (!Sim.beginCrewControl(SelectedCrewId)) return;

    bIsDragSelecting = false;
    if (ChunkBuilder)
    {
        const float TileCm = static_cast<float>(Sim.grid().tileSizeCm());
        ChunkBuilder->UpdateHoverReticle(false, HoveredTile, TileCm, FVector::ZeroVector, false, false);
        ChunkBuilder->UpdateDragSelectionPreview(false, HoveredTile, HoveredTile, TileCm, false);
    }
    bHasHoveredTile = false;
    HoveredUnitId = 0;
    HoveredTileInfo.Reset();
    SimSub->SetHoveredTileSummary(HoveredTileInfo, HoveredTile, false);
    CreatureViewRotation = FRotator(0.0f, Actor->GetActorRotation().Yaw - kForwardYawOffsetDeg, 0.0f);
    Actor->SetActorHiddenInGame(true);
    Actor->SetActorEnableCollision(false);
    SyncDelverLanternVisibility(SelectedCrewId, false);
    SetViewTarget(CreatureCamera);
    bShowMouseCursor = false;
    FInputModeGameOnly InputMode;
    InputMode.SetConsumeCaptureMouseDown(false);
    SetInputMode(InputMode);
    UpdateCreatureView(0.0f, 0.0f);
}

void ADungeonPlayerController::ExitCreatureView()
{
    if (!IsInCreatureView()) return;

    if (UDungeonSimSubsystem* SimSub = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDungeonSimSubsystem>() : nullptr)
    {
        auto& Sim = SimSub->GetSim();
        const uint64 ControlledId = Sim.controlledCrew();
        Sim.endCrewControl();
        const auto It = Sim.creatures().find(ControlledId);
        if (ASkeletalMeshActor* Actor = UnitActors.FindRef(ControlledId);
            IsValid(Actor) && It != Sim.creatures().end() && It->second.isAlive() && !It->second.hasLeft())
        {
            Actor->SetActorHiddenInGame(false);
            Actor->SetActorEnableCollision(true);
            SyncDelverLanternVisibility(ControlledId, true);
            UnitWanderTargets.Add(ControlledId, Actor->GetActorLocation());
            UnitWanderWait.Add(ControlledId, 2.0f);
        }
    }
    if (StrategyCam) SetViewTarget(StrategyCam);
    RestoreStrategyInput();
}

void ADungeonPlayerController::UpdateCreatureView(float DeltaTime, float SimDelta)
{
    UDungeonSimSubsystem* SimSub = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDungeonSimSubsystem>() : nullptr;
    if (!SimSub) { ExitCreatureView(); return; }

    const auto& Sim = SimSub->GetSim();
    const uint64 ControlledId = Sim.controlledCrew();
    const auto It = Sim.creatures().find(ControlledId);
    ASkeletalMeshActor* Actor = UnitActors.FindRef(ControlledId);
    if (!IsValid(Actor) || It == Sim.creatures().end() || !It->second.isAlive() || It->second.hasLeft() ||
        Sim.outcome() != devil::core::CampaignOutcome::InProgress)
    {
        ExitCreatureView();
        return;
    }

    float MouseX = 0.0f, MouseY = 0.0f;
    if (DeltaTime > 0.0f) GetInputMouseDelta(MouseX, MouseY);
    CreatureViewRotation.Yaw = FRotator::NormalizeAxis(CreatureViewRotation.Yaw + MouseX * 0.16f);
    CreatureViewRotation.Pitch = FMath::Clamp(CreatureViewRotation.Pitch - MouseY * 0.16f, -80.0f, 80.0f);
    const FRotationMatrix Facing(FRotator(0.0f, CreatureViewRotation.Yaw, 0.0f));
    const int32 Forward = IsInputKeyDown(EKeys::W) - IsInputKeyDown(EKeys::S);
    const int32 Strafe = IsInputKeyDown(EKeys::D) - IsInputKeyDown(EKeys::A);
    const FVector Move = Facing.GetUnitAxis(EAxis::X) * Forward + Facing.GetUnitAxis(EAxis::Y) * Strafe;
    FVector Position = Actor->GetActorLocation();
    if (SimDelta > 0.0f && !Move.IsNearlyZero())
    {
        const float StepSeconds = FMath::Min(DeltaTime, 0.05f);
        const FVector Step = Move.GetSafeNormal2D() * SpeciesMoveSpeedCmPerSec(It->second.species(), true) * StepSeconds;
        const auto& Grid = Sim.grid();
        const float TileCm = static_cast<float>(Grid.tileSizeCm());
        const auto Heart = Sim.genReport().heartCoord;
        const FVector HeartCenter((Heart.x + 0.5f) * TileCm, (Heart.y + 0.5f) * TileCm, 0.0f);
        auto CanStep = [&](const FVector& Candidate)
        {
            if (FVector::Dist2D(Candidate, HeartCenter) < 235.0f &&
                FVector::Dist2D(Candidate, HeartCenter) < FVector::Dist2D(Position, HeartCenter)) return false;
            constexpr float Radius = 24.0f;
            for (const float X : { -Radius, Radius })
            {
                for (const float Y : { -Radius, Radius })
                {
                    const auto Tile = Grid.worldCmToTile(Candidate.X + X, Candidate.Y + Y);
                    if (!Sim.pathfinder().isWalkable(Tile.x, Tile.y) ||
                        Grid.getVisibility(Tile.x, Tile.y) == devil::core::Visibility::Unexplored) return false;
                }
            }
            return true;
        };
        const FVector Horizontal = Position + FVector(Step.X, 0.0f, 0.0f);
        if (CanStep(Horizontal)) Position = Horizontal;
        const FVector Vertical = Position + FVector(0.0f, Step.Y, 0.0f);
        if (CanStep(Vertical)) Position = Vertical;
    }
    Actor->SetActorLocationAndRotation(Position, FRotator(0.0f, CreatureViewRotation.Yaw + kForwardYawOffsetDeg, 0.0f));
    const FDevilUnitCatalogEntry* Entry = FDevilUnitCatalog::Get().FindBySpecies(It->second.species());
    const float EyeHeight = (Entry ? Entry->TargetHeightCm : 182.0f) * 0.85f;
    CreatureCamera->SetActorLocationAndRotation(FVector(Position.X, Position.Y, EyeHeight), CreatureViewRotation);
}

void ADungeonPlayerController::HandleLeftPress()
{
    UDungeonSimSubsystem* SimSub = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDungeonSimSubsystem>() : nullptr;
    if (!SimSub || SimSub->IsOptionsOpen() || SimSub->IsMenuBarOpen() ||
        SimSub->IsDebugPanelOpen() || SimSub->IsCrewRosterOpen() || IsInCreatureView() || SimSub->GetSim().heldCrew() != 0)
    {
        return;
    }

    float MouseX = 0.0f, MouseY = 0.0f;
    if (GetMousePosition(MouseX, MouseY))
    {
        if (ADevilApproachesHUD* H = Cast<ADevilApproachesHUD>(GetHUD()))
        {
            if (H->IsPointInHUDChrome(MouseX, MouseY))
            {
                return;
            }
        }
    }

    UpdateHoveredTile();
    const auto& Sim = SimSub->GetSim();
    const auto Crew = Sim.creatures().find(HoveredUnitId);
    if (Crew != Sim.creatures().end() && Crew->second.owner() == devil::core::FactionId::Player &&
        Crew->second.isAlive() && !Crew->second.hasLeft())
    {
        SelectedCrewId = HoveredUnitId;
        PlayCharacterSfx(UnitCharacterFolder(Crew->second.species()));
        if (IsInputKeyDown(EKeys::LeftShift) || IsInputKeyDown(EKeys::RightShift)) return;
    }
    else
    {
        FHitResult EnemyHit;
        if (GetHitResultUnderCursor(ECC_Visibility, false, EnemyHit) && EnemyHit.bBlockingHit && EnemyHit.GetActor())
        {
            AActor* HitAct = EnemyHit.GetActor();
            if (HitAct == ActiveBossActor)
            {
                PlayCharacterSfx(TEXT("BOSS_10_BELLBACK"));
                return;
            }
            for (const auto& EPair : SpatialEnemyActors)
            {
                if (EPair.Value == HitAct)
                {
                    PlayCharacterSfx(TEXT("ENEMY_SOLDIER"));
                    return;
                }
            }
        }
    }
    if (HoveredUnitId != 0 && SimSub->GetSim().pickUpCrew(HoveredUnitId))
    {
        if (ASkeletalMeshActor* Actor = UnitActors.FindRef(HoveredUnitId))
        {
            Actor->SetActorHiddenInGame(true);
            Actor->SetActorEnableCollision(false);
            SyncDelverLanternVisibility(HoveredUnitId, false);
        }
        CurrentMouseCursor = EMouseCursor::GrabHandClosed;
        PlaySfx(TEXT("SFX_UI_CLICK_01"));
        Toast(TEXT("Crew picked up. Right-click owned floor to drop."));
        return;
    }

    if (!bHasHoveredTile) return;
    bIsDragSelecting = true;
    DragStartTile = HoveredTile;
    DragCurrentTile = HoveredTile;
}

void ADungeonPlayerController::HandleRightPress()
{
    UDungeonSimSubsystem* SimSub = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDungeonSimSubsystem>() : nullptr;
    if (!SimSub || SimSub->IsOptionsOpen() || SimSub->IsMenuBarOpen() ||
        SimSub->IsDebugPanelOpen() || SimSub->IsCrewRosterOpen())
    {
        return;
    }

    auto& Sim = SimSub->GetSim();
    const uint64 HeldId = Sim.heldCrew();
    if (HeldId == 0) return;
    ASkeletalMeshActor* Actor = UnitActors.FindRef(HeldId);
    if (!IsValid(Actor)) return;

    UpdateHoveredTile();
    if (!bHasHoveredTile) return;
    const float TileCm = static_cast<float>(Sim.grid().tileSizeCm());
    const auto HeartTile = Sim.genReport().heartCoord;
    const FVector HeartCenter((HeartTile.x + 0.5f) * TileCm, (HeartTile.y + 0.5f) * TileCm, 0.0f);
    FVector DropPoint((HoveredTile.x + 0.5f) * TileCm, (HoveredTile.y + 0.5f) * TileCm, UnitBaseZ.FindRef(HeldId));
    if (FVector::Dist2D(DropPoint, HeartCenter) < 235.0f)
    {
        const float Offset = FMath::Max(0.0f, TileCm * 0.5f - 18.0f);
        DropPoint.X += DropPoint.X >= HeartCenter.X ? Offset : -Offset;
        DropPoint.Y += DropPoint.Y >= HeartCenter.Y ? Offset : -Offset;
    }

    if (FVector::Dist2D(DropPoint, HeartCenter) < 235.0f || !Sim.dropCrew(HoveredTile))
    {
        PlaySfx(TEXT("SFX_ERROR_BUZZ_01"));
        Toast(TEXT("Choose owned floor clear of the Dungeon Heart."));
        return;
    }

    Actor->SetActorLocation(DropPoint, false, nullptr, ETeleportType::TeleportPhysics);
    Actor->SetActorHiddenInGame(false);
    Actor->SetActorEnableCollision(true);
    SyncDelverLanternVisibility(HeldId, true);
    UnitWanderTargets.Add(HeldId, DropPoint);
    UnitWanderWait.Add(HeldId, 2.0f);
    CurrentMouseCursor = DefaultMouseCursor;
    PlaySfx(TEXT("SFX_CREATURE_DROP_01"));
    if (const auto* Dropped = Sim.creatures().find(HeldId) != Sim.creatures().end() ? &Sim.creatures().at(HeldId) : nullptr)
    {
        PlayCharacterSfx(UnitCharacterFolder(Dropped->species()));
    }
}

void ADungeonPlayerController::HandleLeftRelease()
{
    if (!bIsDragSelecting) return;
    bIsDragSelecting = false;

    if (bHasHoveredTile) DragCurrentTile = HoveredTile;
    devil::core::TileCoord MinT, MaxT;
    GetDragRect(MinT, MaxT);

    if (ChunkBuilder)
    {
        ChunkBuilder->UpdateDragSelectionPreview(false, {0, 0}, {0, 0}, 200.0f, false);
    }

    CommitDragSelection(MinT, MaxT);
}

void ADungeonPlayerController::CommitDragSelection(const devil::core::TileCoord& MinTile, const devil::core::TileCoord& MaxTile)
{
    UDungeonSimSubsystem* SimSub = GetGameInstance() ? GetGameInstance()->GetSubsystem<UDungeonSimSubsystem>() : nullptr;
    if (!SimSub) return;
    auto& Sim = SimSub->GetSim();
    const auto& Grid = Sim.grid();

    const int32 X0 = FMath::Clamp(MinTile.x, 0, Grid.width() - 1);
    const int32 X1 = FMath::Clamp(MaxTile.x, 0, Grid.width() - 1);
    const int32 Y0 = FMath::Clamp(MinTile.y, 0, Grid.height() - 1);
    const int32 Y1 = FMath::Clamp(MaxTile.y, 0, Grid.height() - 1);

    const bool bSingleClick = (X0 == X1 && Y0 == Y1);
    if (bSingleClick)
    {
        // Clicking an existing placed Door toggles Locked/Unlocked (blocks all units when locked)
        if (const devil::core::DoorInstance* ClickedDoor = Sim.doorAt({X0, Y0}))
        {
            const bool bWasLocked = ClickedDoor->locked;
            if (Sim.toggleDoorLock({X0, Y0}))
            {
                if (ChunkBuilder) ChunkBuilder->SyncFromSubsystem();
                PlaySfx(bWasLocked ? TEXT("SFX_DOOR_UNLOCK_01") : TEXT("SFX_DOOR_LOCK_01"));
                Toast(bWasLocked
                    ? FString::Printf(TEXT("Door Lv.%d UNLOCKED (HP %d/%d) — crew pass, enemies blocked"), ClickedDoor->level, ClickedDoor->hp, ClickedDoor->maxHp)
                    : FString::Printf(TEXT("Door Lv.%d LOCKED (HP %d/%d) — all units blocked"), ClickedDoor->level, ClickedDoor->hp, ClickedDoor->maxHp));
                return;
            }
        }
        const devil::core::RoomId ClickedRoomId = Grid.getRoomId(X0, Y0);
        if (ClickedRoomId != 0)
        {
            if (const devil::core::RoomInstance* Room = Sim.rooms().getRoom(ClickedRoomId))
            {
                SelectedRoomId = ClickedRoomId;
                TArray<FIntPoint> RoomCells;
                RoomCells.Reserve(static_cast<int32>(Room->cells.size()));
                for (const auto& Cell : Room->cells)
                {
                    RoomCells.Add(FIntPoint(Cell.x, Cell.y));
                }
                if (ChunkBuilder)
                {
                    const float TileCm = static_cast<float>(Grid.tileSizeCm());
                    ChunkBuilder->UpdateSelectedRoomHighlight(RoomCells, TileCm);
                }
                PlaySfx(TEXT("SFX_ROOM_SELECT_01"));
                Toast(FString::Printf(TEXT("%s Lv.%d | %d tiles | Cond %d/1000"),
                    RoomLabel(Room->type),
                    Room->level,
                    static_cast<int32>(Room->cells.size()),
                    static_cast<int32>(Room->condition)));
                return;
            }
        }
    }

    ClearSelectedRoom();

    if (ActiveTool == EBuildTool::Door)
    {
        if (Sim.placeDoor({X0, Y0}))
        {
            if (ChunkBuilder) ChunkBuilder->SyncFromSubsystem();
            PlaySfx(TEXT("SFX_DOOR_PLACE_01"));
            Toast(FString::Printf(TEXT("Placed Door Lv.1 at (%d, %d) — click to Lock/Unlock"), X0, Y0));
        }
        else
        {
            PlaySfx(TEXT("SFX_ERROR_BUZZ_01"));
            Toast(TEXT("Requires a Workshop (Forge), 100G + 40 Ore, and claimed floor tile."));
        }
        return;
    }
    if (ActiveTool == EBuildTool::Trap)
    {
        if (Sim.placeTrap(devil::core::TrapKind::Spike, {X0, Y0}))
        {
            if (ChunkBuilder) ChunkBuilder->SyncFromSubsystem();
            PlaySfx(TEXT("SFX_TRAP_PLACE_01"));
            Toast(FString::Printf(TEXT("Placed Spike Trap at (%d, %d)"), X0, Y0));
        }
        else
        {
            PlaySfx(TEXT("SFX_ERROR_BUZZ_01"));
            Toast(TEXT("Requires a Workshop (Forge), 80G + 30 Ore, and claimed floor tile."));
        }
        return;
    }

    if (ActiveTool == EBuildTool::DigClaim)
    {
        int32 QueuedCount = 0;
        for (int32 y = Y0; y <= Y1; ++y)
        {
            for (int32 x = X0; x <= X1; ++x)
            {
                if (Sim.queueDigAndClaim({x, y}, 10))
                {
                    ++QueuedCount;
                }
            }
        }

        if (QueuedCount > 0)
        {
            if (ChunkBuilder) ChunkBuilder->SyncQueuedJobHighlights();
            PlaySfxVaried(TEXT("SFX_DIG_STRIKE"), 4);
            Toast(QueuedCount == 1
                ? FString::Printf(TEXT("Queued Dig/Claim at (%d, %d)"), X0, Y0)
                : FString::Printf(TEXT("Queued %d Dig/Claim tile(s) [%dx%d box]"), QueuedCount, X1 - X0 + 1, Y1 - Y0 + 1));
        }
        else
        {
            PlaySfx(TEXT("SFX_ERROR_BUZZ_01"));
            Toast(TEXT("No diggable or unclaimed tiles in selection"));
        }
        return;
    }

    devil::core::RoomType Type = devil::core::RoomType::Treasury;
    int64 GoldPerTile = 50, StonePerTile = 20;
    switch (ActiveTool)
    {
        case EBuildTool::Treasury:        Type = devil::core::RoomType::Treasury;        GoldPerTile = 50;  StonePerTile = 20; break;
        case EBuildTool::Lair:            Type = devil::core::RoomType::Lair;            GoldPerTile = 40;  StonePerTile = 20; break;
        case EBuildTool::AnimalPen:       Type = devil::core::RoomType::AnimalPen;       GoldPerTile = 60;  StonePerTile = 25; break;
        case EBuildTool::TrainingChamber: Type = devil::core::RoomType::TrainingChamber; GoldPerTile = 80;  StonePerTile = 30; break;
        case EBuildTool::Archive:         Type = devil::core::RoomType::Archive;         GoldPerTile = 100; StonePerTile = 35; break;
        case EBuildTool::Workshop:        Type = devil::core::RoomType::Forge;           GoldPerTile = 90;  StonePerTile = 30; break;
        case EBuildTool::Stockpile:       Type = devil::core::RoomType::Stockpile;       GoldPerTile = 45;  StonePerTile = 15; break;
        default: break;
    }

    std::vector<devil::core::TileCoord> ValidTiles;
    for (int32 y = Y0; y <= Y1; ++y)
    {
        for (int32 x = X0; x <= X1; ++x)
        {
            if (Grid.getMaterial(x, y) == devil::core::Material::Empty && Grid.getRoomId(x, y) == 0)
            {
                ValidTiles.push_back({x, y});
            }
        }
    }

    if (ValidTiles.empty())
    {
        PlaySfx(TEXT("SFX_ERROR_BUZZ_01"));
        Toast(TEXT("Dig out floor tiles first before building a room!"));
        return;
    }

    for (const auto& t : ValidTiles)
    {
        Sim.grid().claimTile(t.x, t.y, devil::core::FactionId::Player, false);
    }

    const int64 TotalGold = GoldPerTile * static_cast<int64>(ValidTiles.size());
    const int64 TotalStone = StonePerTile * static_cast<int64>(ValidTiles.size());
    const devil::core::RoomId Rid = Sim.buildRoomWithCost(
        Type, devil::core::FactionId::Player, ValidTiles,
        TotalGold * devil::core::kMilliScale,
        TotalStone * devil::core::kMilliScale);

    if (Rid != 0)
    {
        if (ChunkBuilder) ChunkBuilder->SyncFromSubsystem();
        PlaySfx(TEXT("SFX_ROOM_BUILD_01"));
        Toast(FString::Printf(TEXT("Built %s #%llu (%d tile(s), -%lldG -%lldS)"),
            RoomLabel(Type), static_cast<unsigned long long>(Rid),
            static_cast<int32>(ValidTiles.size()), TotalGold, TotalStone));
    }
    else
    {
        PlaySfx(TEXT("SFX_ERROR_BUZZ_01"));
        Toast(FString::Printf(TEXT("Cannot build %s (need %lldG, %lldS for %d tile(s))"),
            RoomLabel(Type), TotalGold, TotalStone, static_cast<int32>(ValidTiles.size())));
    }
}
