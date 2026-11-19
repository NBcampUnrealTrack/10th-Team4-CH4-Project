#include "PDPlayerCharacter.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "EnhancedInputComponent.h"
#include "InputActionValue.h"
#include "Math/RotationMatrix.h"
#include "Actor/Weapon/WeaponBase.h"
#include "Player/PlayerController/PDPlayerController.h"
#include "Player/PlayerState/PDPlayerState.h"
#include "Player/Weapon/PDWeaponComponent.h"
#include "Player/Inventory/PDInventoryComponent.h"
#include "Core/GameStateBase/PDGameStateBase.h"
#include "DrawDebugHelpers.h"
#include "JUtility.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "Net/UnrealNetwork.h"
#include "Subsystems/ImportantObjectsCache.h"
#include "UI/PDRevivePromptWidget.h"

APDPlayerCharacter::APDPlayerCharacter()
{
	// 멀티 플레이어 복제 활성화
	bReplicates = true;

	// 캐릭터 회전
	bUseControllerRotationYaw = true;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;

	// 이동 방향에 따른 캐릭터 회전 비활성화
	GetCharacterMovement()->bOrientRotationToMovement = false;

	// 1인칭 카메라
	FPCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FPCamera"));
	FPCamera->SetupAttachment(GetCapsuleComponent());
	FPCamera->bUsePawnControlRotation = true;

    // 무기 컴포넌트 초기화
    WeaponComponent = CreateDefaultSubobject<UPDWeaponComponent>(TEXT("WeaponComponent"));
}

void APDPlayerCharacter::BeginPlay()
{
    Super::BeginPlay();
    
    UImportantObjectsCache* ImportantObjectsCache = GetWorld()->GetSubsystem<UImportantObjectsCache>();
    ImportantObjectsCache->AddSpawnedPlayerCharacter(this);

    TArray<USkeletalMeshComponent*> MeshComponents;
    GetComponents<USkeletalMeshComponent>(MeshComponents);

    for (USkeletalMeshComponent* Component : MeshComponents)
    {
        if (Component && Component->GetFName() == FName(TEXT("Head")))
        {
            HeadMesh = Component;
            break;
        }
    }

    if (HasAuthority())
    {
        if (APDPlayerState* PS = GetPlayerState<APDPlayerState>())
        {
            PS->OnDeathChanged.AddUniqueDynamic(this, &APDPlayerCharacter::OnPlayerDeathStateChanged);
        }
    }
}

void APDPlayerCharacter::OnRep_PlayerState()
{
    Super::OnRep_PlayerState();

    if (APDPlayerState* PS = GetPlayerState<APDPlayerState>())
    {
        PS->OnDeathChanged.AddUniqueDynamic(this, &APDPlayerCharacter::OnPlayerDeathStateChanged);
        PS->OnWeaponChanged.AddUniqueDynamic(this, &APDPlayerCharacter::HandleWeaponChanged);

        UpdateCameraForEquippedWeapon();

        if (PS->IsDead())
        {
            OnPlayerDeathStateChanged(true);
        }
    }
}

float APDPlayerCharacter::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
    if (!HasAuthority() || DamageAmount <= 0.f)
    {
        return 0.f;
    }

    const float ActualDamage = Super::TakeDamage(
        DamageAmount,
        DamageEvent,
        EventInstigator,
        DamageCauser
    );

    APDPlayerState* PS = GetPlayerState<APDPlayerState>();

    if (!PS || PS->IsDead())
    {
        return 0.f;
    }

    const float CurrentHealth = PS->GetCurrentHealth();
    PS->SetCurrentHealth(CurrentHealth - ActualDamage);

    if (PS->GetCurrentHealth() <= 0.f)
    {
        DeathMontageIndex = FMath::RandRange(0, 2);
        PS->SetIsDead(true);
    }
    else
    {
        // 생존 중일 때 피격 애니메이션 재생
        Multicast_PlayHitReact();
    }

    return ActualDamage;
}

void APDPlayerCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    Super::EndPlay(EndPlayReason);
    
    UImportantObjectsCache* ImportantObjectsCache = GetWorld()->GetSubsystem<UImportantObjectsCache>();
    JASSERT(ImportantObjectsCache, "ImportantObjectsCache is null in APDPlayerCharacter::EndPlay");
    
    ImportantObjectsCache->RemoveSpawnedPlayerCharacter(this);
}

bool APDPlayerCharacter::CanPlayerAct() const
{
    const APDPlayerState* PS = GetPlayerState<APDPlayerState>();

    return PS && !PS->IsDead();
}

bool APDPlayerCharacter::CanUseCombatInput() const
{
    if (!CanPlayerAct())
    {
        return false;
    }

    const APDPlayerController* PC = Cast<APDPlayerController>(GetController());

    if (PC && (PC->IsShopOpen() || PC->IsPauseMenuOpen()))
    {
        return false;
    }

    return true;
}

void APDPlayerCharacter::StopFiring()
{
    if (IsLocallyControlled())
    {
        Server_StopAttack();
    }
}

bool APDPlayerCharacter::CanFire() const
{
    if (!HasAuthority() || !WeaponComponent || bIsReloading)
    {
        return false;
    }

    const float CurrentFireInterval = WeaponComponent->GetCurrentFireInterval();

    if (CurrentFireInterval <= 0.0f)
    {
        return false;
    }

    const float CurrentTime = GetWorld()->GetTimeSeconds();

    // 연사 속도 제한
    if (LastFireTime >= 0.0f && CurrentTime - LastFireTime < CurrentFireInterval)
    {
        return false;
    }

    return true;
}

bool APDPlayerCharacter::IsPlayerDead() const
{
    const APDPlayerState* PS = GetPlayerState<APDPlayerState>();

    return PS && PS->IsDead();
}

void APDPlayerCharacter::Multicast_PlayHitReact_Implementation()
{
    APDPlayerState* PS = GetPlayerState<APDPlayerState>();

    if (!PS)
    {
        return;
    }

    UAnimMontage* SelectedMontage = nullptr;

    switch (PS->GetEquippedWeaponSlot())
    {
    case EWeaponSlot::Primary:
        SelectedMontage = PrimaryHitReactMontage;
        break;

    case EWeaponSlot::Secondary:
        SelectedMontage = SecondaryHitReactMontage;
        break;

    default:
        return;
    }

    if (SelectedMontage)
    {
        if (UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance())
        {
            AnimInstance->Montage_Play(SelectedMontage);
        }
    }
}

void APDPlayerCharacter::Multicast_PlayEquipPrimaryMontage_Implementation()
{
    if (!EquipPrimaryMontage || !GetMesh())
    {
        return;
    }

    UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();

    if (!AnimInstance)
    {
        return;
    }

    AnimInstance->Montage_Play(EquipPrimaryMontage);
}

void APDPlayerCharacter::Multicast_PlayEquipSecondaryMontage_Implementation()
{
    if (!EquipSecondaryMontage || !GetMesh())
    {
        return;
    }

    UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();

    if (!AnimInstance)
    {
        return;
    }

    AnimInstance->Montage_Play(EquipSecondaryMontage);
}

void APDPlayerCharacter::HandleEquipPrimaryNotify()
{
    // 서버에서만 작동
    if (!HasAuthority() || !WeaponComponent)
    {
        return;
    }

    APDPlayerState* PS = GetPlayerState<APDPlayerState>();

    if (!PS || PS->IsDead())
    {
        return;
    }

    WeaponComponent->EquipWeapon(EWeaponSlot::Primary);
}

void APDPlayerCharacter::HandleEquipSecondaryNotify()
{
    // 서버에서만 작동
    if (!HasAuthority() || !WeaponComponent)
    {
        return;
    }

    APDPlayerState* PS = GetPlayerState<APDPlayerState>();

    if (!PS || PS->IsDead())
    {
        return;
    }


    WeaponComponent->EquipWeapon(EWeaponSlot::Secondary);
}

void APDPlayerCharacter::HandleWeaponChanged()
{
    UpdateCameraForEquippedWeapon();
}

void APDPlayerCharacter::UpdateCameraForEquippedWeapon()
{
    if (!IsValid(FPCamera))
    {
        return;
    }

    // 로컬 플레이어의 PlayerController
    APlayerController* LocalPC = UGameplayStatics::GetPlayerController(this, 0);

    const bool bIsLocalPlayer = IsLocallyControlled();
    const bool bIsSpectated = IsValid(LocalPC) && LocalPC->GetViewTarget() == this;

    if (!bIsLocalPlayer && !bIsSpectated)
    {
        return;
    }

    APDPlayerState* PS = GetPlayerState<APDPlayerState>();
    if (!PS || PS->IsDead())
    {
        return;
    }

    // 사망한 상태에서는 카메라 위치 변경 안 함
    if (FPCamera->GetAttachParent() != GetCapsuleComponent())
    {
        return;
    }

    // 장착 슬롯에 따라 카메라 위치 변경
    const FVector NewCameraLocation =PS->GetEquippedWeaponSlot() == EWeaponSlot::Primary? PrimaryCameraLocation : SecondaryCameraLocation;

    FPCamera->SetRelativeLocation(NewCameraLocation);
}

void APDPlayerCharacter::HandleSpectatedPlayerDeath()
{
    if (!IsLocallyControlled() || !IsPlayerDead())
    {
        return;
    }

    APDPlayerController* PC = Cast<APDPlayerController>(GetController());

    if (!IsValid(PC))
    {
        return;
    }

    UImportantObjectsCache* Cache = GetWorld()->GetSubsystem<UImportantObjectsCache>();

    if (!Cache)
    {
        return;
    }

    const TArray<TObjectPtr<APDPlayerCharacter>>& PlayerCharacters = Cache->GetSpawnedPlayerCharacters();

    if (PlayerCharacters.IsEmpty())
    {
        PC->SetViewTargetWithBlend(this, 0.25f);
        return;
    }

    // 현재 관전 중이던 플레이어의 목록상 위치
    AActor* CurrentViewTarget = PC->GetViewTarget();

    const int32 CurrentIndex = PlayerCharacters.IndexOfByPredicate(
        [CurrentViewTarget](const TObjectPtr<APDPlayerCharacter>& Character)
        {
            return Character.Get() == CurrentViewTarget;
        }
    );

    // 다음 순서부터 생존 플레이어 탐색
    for (int32 Offset = 1; Offset <= PlayerCharacters.Num(); ++Offset)
    {
        const int32 CandidateIndex = CurrentIndex == INDEX_NONE ? Offset - 1 : (CurrentIndex + Offset) % PlayerCharacters.Num();

        APDPlayerCharacter* Candidate = PlayerCharacters[CandidateIndex].Get();

        if (!IsValid(Candidate) || Candidate == this || !Candidate->IsAlive())
        {
            continue;
        }

        PC->SetViewTargetWithBlend(Candidate, 0.25f);
        return;
    }

    // 생존 플레이어가 없다면 자신의 카메라로 복귀
    PC->SetViewTargetWithBlend(this, 0.25f);
}

void APDPlayerCharacter::OnPlayerDeathStateChanged(bool bIsDead)
{
    // 부활
    if (!bIsDead)
    {
        // 충돌 복구
        GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);

        // 이동 복구
        GetCharacterMovement()->SetMovementMode(MOVE_Walking);

        // 캐릭터 회전 설정 복구
        bUseControllerRotationYaw = true;
        bUseControllerRotationPitch = false;
        bUseControllerRotationRoll = false;
        
        // 소유 클라이언트 카메라 및 머리 상태 복구
        if (HasAuthority())
        {
            Client_RestoreCameraOnRevive();
        }

        return;
    }
    // 사망
    else
    {
        // 재생 중인 몽타주 중단
        UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();

        if (AnimInstance)
        {
            AnimInstance->Montage_Stop(0.1f);
        }

        if (HasAuthority())
        {
            bIsFiring = false;
            GetWorld()->GetTimerManager().ClearTimer(FireTimerHandle);

            // 소유 클라이언트에서 머리 표시
            Client_ShowHeadOnDeath();
        }

        // 이동 중지
        GetCharacterMovement()->StopMovementImmediately();
        GetCharacterMovement()->DisableMovement();

        // 캐릭터 회전 고정
        bUseControllerRotationYaw = false;
        bUseControllerRotationPitch = false;
        bUseControllerRotationRoll = false;

        // 충돌 비활성화
        GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

        // 관전 중인 플레이어가 사망했는지 확인
        APlayerController* LocalPC = UGameplayStatics::GetPlayerController(this, 0);    

        if (IsValid(LocalPC) && LocalPC->GetViewTarget() == this)
        {
            APDPlayerCharacter* LocalPlayerCharacter = Cast<APDPlayerCharacter>(LocalPC->GetPawn());

            if (IsValid(LocalPlayerCharacter) && LocalPlayerCharacter != this)
            {
                LocalPlayerCharacter->HandleSpectatedPlayerDeath();
            }
        }
    }
}

void APDPlayerCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(APDPlayerCharacter, bIsReloading);
    DOREPLIFETIME(APDPlayerCharacter, ReloadStartServerTime);
    DOREPLIFETIME(APDPlayerCharacter, ReloadDuration);
    DOREPLIFETIME(APDPlayerCharacter, DeathMontageIndex);
}

void APDPlayerCharacter::UpdateNearbyReviveTarget()
{
    if (!IsLocallyControlled() || !RevivePromptWidget)
    {
        return;
    }

    // 사망한 상태에선 부활 UI 표시 안 함
    APDPlayerState* MyPlayerState = GetPlayerState<APDPlayerState>();

    if (!MyPlayerState || MyPlayerState->IsDead())
    {
        CurrentReviveTarget.Reset();
        RevivePromptWidget->SetVisibility(ESlateVisibility::Collapsed);
        return;
    }

    UImportantObjectsCache* Cache = GetWorld()->GetSubsystem<UImportantObjectsCache>();

    if (!Cache)
    {
        CurrentReviveTarget.Reset();
        RevivePromptWidget->SetVisibility(ESlateVisibility::Collapsed);
        return;
    }

    APDPlayerCharacter* NearestTarget = nullptr;

    float NearestDistanceSquared = FMath::Square(ReviveInteractionDistance);

    // 캐시에 등록된 플레이어 중 가장 가까운 부활 대상 탐색
    for (const TObjectPtr<APDPlayerCharacter>& OtherCharacter : Cache->GetSpawnedPlayerCharacters())
    {
        if (!IsValid(OtherCharacter) || OtherCharacter == this)
        {
            continue;
        }

        APDPlayerState* OtherPlayerState = OtherCharacter->GetPlayerState<APDPlayerState>();

        // 사망한 플레이어만 부활시킴
        if (!OtherPlayerState || !OtherPlayerState->IsDead())
        {
            continue;
        }

        // 거리 검사
        const float DistanceSquared = FVector::DistSquared(GetActorLocation(), OtherCharacter->GetActorLocation());

        if (DistanceSquared <= NearestDistanceSquared)
        {
            NearestDistanceSquared = DistanceSquared;
            NearestTarget = OtherCharacter;
        }
    }
    
    CurrentReviveTarget = NearestTarget;

    RevivePromptWidget->SetVisibility(NearestTarget ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
}

void APDPlayerCharacter::Multicast_PlayPrimaryFireMontage_Implementation()
{
    APDPlayerState* PS = GetPlayerState<APDPlayerState>();

    if (!PS || !GetMesh())
    {
        return;
    }

    int32 MontageIndex = INDEX_NONE;

    switch (PS->GetPrimaryWeapon())
    {
    case EWeaponType::AssaultRifle:
    case EWeaponType::SniperRifle:
        MontageIndex = 0;
        break;

    case EWeaponType::Shotgun:
        MontageIndex = 1;
        break;

    default:
        return;
    }

    if (!PrimaryFireMontages.IsValidIndex(MontageIndex))
    {
        return;
    }

    UAnimMontage* SelectedMontage = PrimaryFireMontages[MontageIndex];

    if (!SelectedMontage)
    {
        return;
    }

    if (UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance())
    {
        AnimInstance->Montage_Play(SelectedMontage);
    }
}

void APDPlayerCharacter::Multicast_PlaySecondaryFireMontage_Implementation()
{
    if (!SecondaryFireMontage || !GetMesh())
    {
        return;
    }

    UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();

    if (!AnimInstance)
    {
        return;
    }

    AnimInstance->Montage_Play(SecondaryFireMontage);
}

void APDPlayerCharacter::Multicast_PlayReloadMontage_Implementation(EWeaponType WeaponType)
{
    UAnimMontage* ReloadMontage = nullptr;

    // 무기 종류에 맞는 재장전 몽타쥬 선택
    switch (WeaponType)
    {
    case EWeaponType::Pistol:
        ReloadMontage = PistolReloadMontage;
        break;

    case EWeaponType::AssaultRifle:
        ReloadMontage = AssaultRifleReloadMontage;
        break;

    case EWeaponType::Shotgun:
        ReloadMontage = ShotgunReloadMontage;
        break;

    default:
        break;
    }

    if (!ReloadMontage || !GetMesh())
    {
        return;
    }

    // 몽타쥬 재생
    if (UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance())
    {
        AnimInstance->Montage_Play(ReloadMontage);
    }
}

float APDPlayerCharacter::GetReloadProgress() const
{
    if (!bIsReloading || ReloadDuration <= 0.0f)
    {
        return 0.0f;
    }

    const float CurrentServerTime = GetWorld()->GetGameState()->GetServerWorldTimeSeconds();
    const float ElapsedTime = CurrentServerTime - ReloadStartServerTime;

    return FMath::Clamp(ElapsedTime / ReloadDuration, 0.0f, 1.0f);
}

void APDPlayerCharacter::Client_ShowHeadOnDeath_Implementation()
{
    if (HeadMesh)
    {
        HeadMesh->SetOwnerNoSee(false);
    }

    if (FPCamera && GetMesh())
    {
        FPCamera->AttachToComponent(GetMesh(), FAttachmentTransformRules::KeepWorldTransform,FName(TEXT("DeathCameraSocket")));
    }
}

void APDPlayerCharacter::Client_RestoreCameraOnRevive_Implementation()
{
    if (HeadMesh)
    {
        HeadMesh->SetOwnerNoSee(true);
    }

    if (!FPCamera || !GetCapsuleComponent())
    {
        return;
    }

    FPCamera->AttachToComponent(GetCapsuleComponent(), FAttachmentTransformRules::SnapToTargetNotIncludingScale);

    APDPlayerState* PS = GetPlayerState<APDPlayerState>();

    if (PS)
    {
        const FVector NewCameraLocation = PS->GetEquippedWeaponSlot() == EWeaponSlot::Primary ? PrimaryCameraLocation : SecondaryCameraLocation;

        FPCamera->SetRelativeLocation(NewCameraLocation);
        FPCamera->SetRelativeRotation(FRotator::ZeroRotator);
    }

    APlayerController* PC = Cast<APlayerController>(GetController());

    if (IsValid(PC))
    {
        PC->SetViewTargetWithBlend(this, 0.25f);
    }
}

bool APDPlayerCharacter::IsAlive()
{
    const APDPlayerState* PS = GetPlayerState<APDPlayerState>();

    return PS && !PS->IsDead();
}

void APDPlayerCharacter::PossessedBy(AController* NewController)
{
    Super::PossessedBy(NewController);

    // 플레이어 부활 위젯 생성
    CreateRevivePromptWidget();

    if (!HasAuthority() || !WeaponComponent)
    {
        return;
    }

    APDPlayerState* PDPlayerState = Cast<APDPlayerState>(GetPlayerState());

    if (!PDPlayerState)
    {
        return;
    }

    PDPlayerState->OnDeathChanged.AddUniqueDynamic(this, &APDPlayerCharacter::OnPlayerDeathStateChanged);
    PDPlayerState->OnWeaponChanged.AddUniqueDynamic(this, &APDPlayerCharacter::HandleWeaponChanged);

    UpdateCameraForEquippedWeapon();

    if (PDPlayerState->IsDead())
    {
        OnPlayerDeathStateChanged(true);
    }

    // 인벤토리 초기화
    PDPlayerState->InitializeDefaultInventory();
}

void APDPlayerCharacter::OnRep_Controller()
{
    Super::OnRep_Controller();

    CreateRevivePromptWidget();
}

void APDPlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent);

	if (!EnhancedInputComponent)
	{
		return;
	}

    // 이동 입력 바인딩
    if (MoveAction)
    {
        EnhancedInputComponent->BindAction(
            MoveAction,
            ETriggerEvent::Triggered,
            this,
            &APDPlayerCharacter::Move
        );
    }

    // 시점 이동 입력 바인딩
    if (LookAction)
    {
        EnhancedInputComponent->BindAction(
            LookAction,
            ETriggerEvent::Triggered,
            this,
            &APDPlayerCharacter::Look
        );
    }

    // 점프 입력 바인딩
    if (JumpAction)
    {
        EnhancedInputComponent->BindAction(
            JumpAction,
            ETriggerEvent::Started,
            this,
            &APDPlayerCharacter::StartJump
        );

        EnhancedInputComponent->BindAction(
            JumpAction,
            ETriggerEvent::Completed,
            this,
            &APDPlayerCharacter::StopJump
        );
    }

    // 달리기 입력 바인딩
    if (SprintAction)
    {
        EnhancedInputComponent->BindAction(
            SprintAction,
            ETriggerEvent::Started,
            this,
            &APDPlayerCharacter::StartSprint
        );

        EnhancedInputComponent->BindAction(
            SprintAction,
            ETriggerEvent::Completed,
            this,
            &APDPlayerCharacter::StopSprint
        );
    }

    // 공격 입력 바인딩
    if (AttackAction)
    {
        EnhancedInputComponent->BindAction(
            AttackAction,
            ETriggerEvent::Started,
            this,
            &APDPlayerCharacter::Attack
        );

        EnhancedInputComponent->BindAction(
            AttackAction,
            ETriggerEvent::Completed,
            this,
            &APDPlayerCharacter::StopAttack
        );
    }

    // 주무기 장착 입력 바인딩
    if (EquipPrimaryAction)
    {
        EnhancedInputComponent->BindAction(
            EquipPrimaryAction,
            ETriggerEvent::Started,
            this,
            &APDPlayerCharacter::EquipPrimary
        );
    }

    // 보조무기 장착 입력 바인딩
    if (EquipSecondaryAction)
    {
        EnhancedInputComponent->BindAction(
            EquipSecondaryAction,
            ETriggerEvent::Started,
            this,
            &APDPlayerCharacter::EquipSecondary
        );
    }

    // 재장전 입력 바인딩
    if (ReloadAction)
    {
        EnhancedInputComponent->BindAction(
            ReloadAction,
            ETriggerEvent::Started,
            this,
            &APDPlayerCharacter::Reload
        );
    }

    // 회복약 사용 입력 바인딩
    if (UseHealPotionAction)
    {
        EnhancedInputComponent->BindAction(
            UseHealPotionAction,
            ETriggerEvent::Started,
            this,
            &APDPlayerCharacter::UseHealPotion
        );
    }

    // 박격포 발사 입력 바인딩
    if (MortarAction)
    {
        EnhancedInputComponent->BindAction(
            MortarAction,
            ETriggerEvent::Started,
            this,
            &APDPlayerCharacter::UseMortar
        );
    }

    // 부활 입력 바인딩
    EnhancedInputComponent->BindAction(
        ReviveAction,
        ETriggerEvent::Started,
        this,
        &APDPlayerCharacter::Revive
    );

    // 관전 대상 전환 입력 바인딩
    EnhancedInputComponent->BindAction(
        SpectateAction,
        ETriggerEvent::Started,
        this,
        &APDPlayerCharacter::Spectate
    );
}

void APDPlayerCharacter::Move(const FInputActionValue& Value)
{
    if (!CanPlayerAct())
    {
        return;
    }

    const FVector2D MovementInput = Value.Get<FVector2D>();
    const FRotator ControlRotation(0.f, GetControlRotation().Yaw, 0.f);

    const FVector ForwardDirection = FRotationMatrix(ControlRotation).GetUnitAxis(EAxis::X);
    const FVector RightDirection = FRotationMatrix(ControlRotation).GetUnitAxis(EAxis::Y);

    AddMovementInput(ForwardDirection, MovementInput.Y);
    AddMovementInput(RightDirection, MovementInput.X);
}

void APDPlayerCharacter::Look(const FInputActionValue& Value)
{
    const FVector2D LookInput = Value.Get<FVector2D>();

    AddControllerYawInput(LookInput.X);
    AddControllerPitchInput(LookInput.Y);
}

void APDPlayerCharacter::Attack(const FInputActionValue& Value)
{
    if (!CanUseCombatInput())
    {
        return;
    }

    Server_Attack();
}

void APDPlayerCharacter::StopAttack()
{
    Server_StopAttack();
}

void APDPlayerCharacter::EquipPrimary(const FInputActionValue& Value)
{
    if (!CanUseCombatInput())
    {
        return;
    }

    Server_EquipWeapon(EWeaponSlot::Primary);
}

void APDPlayerCharacter::EquipSecondary(const FInputActionValue& Value)
{
    if (!CanUseCombatInput())
    {
        return;
    }

    Server_EquipWeapon(EWeaponSlot::Secondary);
}

void APDPlayerCharacter::StartJump(const FInputActionValue& Value)
{
    if (!CanPlayerAct())
    {
        return;
    }

    Jump();
}

void APDPlayerCharacter::StopJump(const FInputActionValue& Value)
{
    StopJumping();
}

void APDPlayerCharacter::StartSprint(const FInputActionValue& Value)
{
    if (!CanPlayerAct())
    {
        return;
    }

    if (UCharacterMovementComponent* Movement = GetCharacterMovement())
    {
        Movement->MaxWalkSpeed = SprintSpeed;
    }

    Server_SetSprinting(true);
}

void APDPlayerCharacter::StopSprint(const FInputActionValue& Value)
{
    if (UCharacterMovementComponent* Movement = GetCharacterMovement())
    {
        Movement->MaxWalkSpeed = NormalSpeed;
    }

    Server_SetSprinting(false);
}

void APDPlayerCharacter::UseHealPotion(const FInputActionValue& Value)
{
    if (!CanUseCombatInput())
    {
        return;
    }

    Server_UseHealPotion();
}

void APDPlayerCharacter::UseMortar(const FInputActionValue& Value)
{
    if (!CanUseCombatInput())
    {
        return;
    }

    APDPlayerController* PC = Cast<APDPlayerController>(GetController());

    if (!IsValid(PC))
    {
        return;
    }

    PC->ServerRPCUseMortar();
}

void APDPlayerCharacter::Reload(const FInputActionValue& Value)
{
    if (!CanUseCombatInput())
    {
        return;
    }

    Server_Reload();
}

void APDPlayerCharacter::Revive(const FInputActionValue& Value)
{
    // 사망한 플레이어는 입력 무시
    APDPlayerState* MyPlayerState = GetPlayerState<APDPlayerState>();

    if (!MyPlayerState || MyPlayerState->IsDead())
    {
        return;
    }

    // 부활 타깃 검사
    APDPlayerCharacter* TargetCharacter = CurrentReviveTarget.Get();

    if (!IsValid(TargetCharacter))
    {
        return;
    }

    Server_RevivePlayer(TargetCharacter);
}

void APDPlayerCharacter::Spectate(const FInputActionValue& Value)
{
    // 사망한 플레이어만 관전 가능
    if (!IsLocallyControlled() || !IsPlayerDead())
    {
        return;
    }

    APDPlayerController* PC = Cast<APDPlayerController>(GetController());

    if (!IsValid(PC))
    {
        return;
    }

    UImportantObjectsCache* Cache = GetWorld()->GetSubsystem<UImportantObjectsCache>();

    if (!Cache)
    {
        return;
    }

    // 관전 가능한 생존 플레이어 목록
    TArray<APDPlayerCharacter*> AlivePlayers;

    for (const TObjectPtr<APDPlayerCharacter>& OtherCharacter : Cache->GetSpawnedPlayerCharacters())
    {
        if (!IsValid(OtherCharacter) || OtherCharacter == this)
        {
            continue;
        }

        if (OtherCharacter->IsAlive())
        {
            AlivePlayers.Add(OtherCharacter);
        }
    }

    // 관전 가능한 플레이어가 없으면 자신의 카메라 유지
    if (AlivePlayers.IsEmpty())
    {
        PC->SetViewTargetWithBlend(this, 0.25f);
        return;
    }

    AActor* CurrentViewTarget = PC->GetViewTarget();

    // 첫 번째 생존 플레이어 관전
    if (CurrentViewTarget == this)
    {
        PC->SetViewTargetWithBlend(AlivePlayers[0], 0.25f);
        AlivePlayers[0]->UpdateCameraForEquippedWeapon();

        return;
    }

    // 다음 플레이어 관전
    const int32 CurrentIndex = AlivePlayers.IndexOfByKey(CurrentViewTarget);

    if (CurrentIndex == INDEX_NONE || CurrentIndex == AlivePlayers.Num() - 1)
    {
        PC->SetViewTargetWithBlend(this, 0.25f);
    }
    else
    {
        APDPlayerCharacter* NextPlayer = AlivePlayers[CurrentIndex + 1];
        PC->SetViewTargetWithBlend(NextPlayer, 0.25f);
        NextPlayer->UpdateCameraForEquippedWeapon();
    }
}

void APDPlayerCharacter::FinishReload()
{
    if (!HasAuthority() || !WeaponComponent)
    {
        return;
    }

    // 실제 탄약 재장전
    WeaponComponent->ReloadMagazine();

    // 재장전 종료
    bIsReloading = false;
    ReloadStartServerTime = 0.0f;
    ReloadDuration = 0.0f;
}

void APDPlayerCharacter::HandleAutoFire()
{
    if (!HasAuthority() || !bIsFiring)
    {
        return;
    }

    APDPlayerState* PDPlayerState = GetPlayerState<APDPlayerState>();

    if (!PDPlayerState || PDPlayerState->IsDead())
    {
        bIsFiring = false;
        GetWorld()->GetTimerManager().ClearTimer(FireTimerHandle);
        return;
    }

    // 현재 장착한 무기 확인
    EWeaponType EquippedWeaponType =
        PDPlayerState->GetEquippedWeaponSlot() == EWeaponSlot::Primary
        ? PDPlayerState->GetPrimaryWeapon()
        : PDPlayerState->GetSecondaryWeapon();

    if (EquippedWeaponType != EWeaponType::AssaultRifle)
    {
        bIsFiring = false;
        GetWorld()->GetTimerManager().ClearTimer(FireTimerHandle);
        return;
    }

    if (FireOnce())
    {
        Multicast_PlayPrimaryFireMontage();
    }
}

void APDPlayerCharacter::CreateRevivePromptWidget()
{
    if (!IsLocallyControlled())
    {
        return;
    }

    if (RevivePromptWidget || !RevivePromptWidgetClass)
    {
        return;
    }

    APlayerController* PC = Cast<APlayerController>(GetController());

    if (!PC)
    {
        return;
    }

    RevivePromptWidget = CreateWidget<UPDRevivePromptWidget>(PC, RevivePromptWidgetClass);

    if (RevivePromptWidget)
    {
        RevivePromptWidget->AddToViewport(10);
        RevivePromptWidget->SetVisibility(ESlateVisibility::Collapsed);

        // 주변 부활 대상 탐색
        GetWorldTimerManager().SetTimer(
            ReviveSearchTimerHandle,
            this,
            &APDPlayerCharacter::UpdateNearbyReviveTarget,
            0.2f,
            true
        );
    }
}

bool APDPlayerCharacter::FireOnce()
{
    if (!CanFire())
    {
        return false;
    }

    // 탄약 소비
    if (!WeaponComponent->ConsumeAmmo(1))
    {
        return false;
    }

    // 총구 화염 및 발사음
    if (AWeaponBase* CurrentWeapon = WeaponComponent->GetCurrentWeaponActor())
    {
        CurrentWeapon->DoFire();
    }

    LastFireTime = GetWorld()->GetTimeSeconds();

    // 발사 시작 위치와 방향 계산
    const FVector Start = FPCamera->GetComponentLocation();
    const FVector Direction = GetBaseAimRotation().Vector();

    // 단일 라인 트레이스 실행
    return FireSingleTrace(Start, Direction);
}

bool APDPlayerCharacter::FireShotgun()
{
    if (!CanFire())
    {
        return false;
    }

    // 탄약 소비: 산탄 개수와 관계없이 1발만 소비
    if (!WeaponComponent->ConsumeAmmo(1))
    {
        return false;
    }

    // 총구 화염 및 발사음
    if (AWeaponBase* CurrentWeapon = WeaponComponent->GetCurrentWeaponActor())
    {
        CurrentWeapon->DoFire();
    }

    LastFireTime = GetWorld()->GetTimeSeconds();

    // 발사 시작 위치와 기본 방향
    const FVector Start = FPCamera->GetComponentLocation();
    const FVector Forward = GetBaseAimRotation().Vector();

    // 산탄총 설정
    const int32 PelletCount = WeaponComponent->GetCurrentPellet();
    const float SpreadAngle = 10.f;

    // 산탄 발사
    for (int32 i = 0; i < PelletCount; ++i)
    {
        const FVector RandomDirection = FMath::VRandCone(Forward, FMath::DegreesToRadians(SpreadAngle));
        FireSingleTrace(Start, RandomDirection);
    }

    return true;
}

bool APDPlayerCharacter::FireSingleTrace(const FVector& Start, const FVector& Direction)
{
    if (!WeaponComponent)
    {
        return false;
    }

    const float AttackRange = WeaponComponent->GetCurrentRange();
    const float Damage = WeaponComponent->GetCurrentDamage();

    if (AttackRange <= 0.0f || Damage <= 0.0f)
    {
        return false;
    }

    const FVector End = Start + (Direction * AttackRange);

    FHitResult HitResult;
    FCollisionQueryParams Params;
    Params.AddIgnoredActor(this);

    const bool bHit = GetWorld()->LineTraceSingleByChannel(
        HitResult,
        Start,
        End,
        ECC_Visibility,
        Params
    );

    DrawDebugLine(
        GetWorld(),
        Start,
        End,
        bHit ? FColor::Green : FColor::Red,
        false,
        2.f,
        0,
        1.f
    );

    if (!bHit)
    {
        return true;
    }

    AActor* HitActor = HitResult.GetActor();

    if (!HitActor || !HitActor->ActorHasTag(FName("Monster")))
    {
        return true;
    }

    UGameplayStatics::ApplyPointDamage(
        HitActor,
        Damage,
        Direction,
        HitResult,
        GetController(),
        this,
        nullptr
    );

    return true;
}

void APDPlayerCharacter::Server_Reload_Implementation()
{
    if (!HasAuthority() || !IsAlive() || !WeaponComponent)
    {
        return;
    }

    // 이미 재장전 중이면 중복 실행 방지
    if (bIsReloading)
    {
        return;
    }

    // 재장전 가능 여부 확인
    if (!WeaponComponent->CanReload())
    {
        return;
    }

    // 연사 중이었다면 발사 중단
    Server_StopAttack();

    // 현재 장착한 무기 종류 확인
    APDPlayerState* PS = GetPlayerState<APDPlayerState>();
    if (!PS)
    {
        return;
    }

    EWeaponType EquippedWeaponType =
        PS->GetEquippedWeaponSlot() == EWeaponSlot::Primary
        ? PS->GetPrimaryWeapon()
        : PS->GetSecondaryWeapon();

    // 재장전 몽타쥬 재생
    Multicast_PlayReloadMontage(EquippedWeaponType);

    // 재장전 시작
    bIsReloading = true;
    ReloadStartServerTime = GetWorld()->GetGameState()->GetServerWorldTimeSeconds();
    ReloadDuration = WeaponComponent->GetCurrentReloadTime();

    // 무기의 재장전 시간만큼 대기
    GetWorldTimerManager().SetTimer(
        ReloadTimerHandle,
        this,
        &APDPlayerCharacter::FinishReload,
        ReloadDuration,
        false
    );
}

void APDPlayerCharacter::Server_Attack_Implementation()
{
    if (!HasAuthority() || bIsFiring)
    {
        return;
    }

    APDPlayerState* PDPlayerState = GetPlayerState<APDPlayerState>();

    if (!PDPlayerState || PDPlayerState->IsDead())
    {
        return;
    }

    EWeaponSlot EquippedSlot = PDPlayerState->GetEquippedWeaponSlot();

    EWeaponType EquippedWeaponType =
        EquippedSlot == EWeaponSlot::Primary
        ? PDPlayerState->GetPrimaryWeapon()
        : PDPlayerState->GetSecondaryWeapon();

    const float CurrentFireInterval = WeaponComponent->GetCurrentFireInterval();

    if (CurrentFireInterval <= 0.0f)
    {
        return;
    }

    // 돌격소총: 연사
    if (EquippedWeaponType == EWeaponType::AssaultRifle)
    {
        bIsFiring = true;

        if (FireOnce())
        {
            Multicast_PlayPrimaryFireMontage();
        }

        // 이후 FireInterval 간격으로 반복 발사
        GetWorld()->GetTimerManager().SetTimer(
            FireTimerHandle,
            this,
            &APDPlayerCharacter::HandleAutoFire,
            CurrentFireInterval,
            true
        );
    }
    // 산탄총: 여러 발의 산탄을 한 번에 발사
    else if (EquippedWeaponType == EWeaponType::Shotgun)
    {
        if (FireShotgun())
        {
            Multicast_PlayPrimaryFireMontage();
        }
    }
    // 권총 및 기타 단발 무기
    else
    {
        if (FireOnce())
        {
            Multicast_PlaySecondaryFireMontage();
        }
    }
}

void APDPlayerCharacter::Server_StopAttack_Implementation()
{
    if (!HasAuthority())
    {
        return;
    }

    bIsFiring = false;

    GetWorld()->GetTimerManager().ClearTimer(FireTimerHandle);
}

void APDPlayerCharacter::Server_SetSprinting_Implementation(bool bIsSprinting)
{
    APDPlayerState* PS = GetPlayerState<APDPlayerState>();

    if (!HasAuthority() || !PS || PS->IsDead())
    {
        return;
    }

    if (UCharacterMovementComponent* Movement = GetCharacterMovement())
    {
        Movement->MaxWalkSpeed = bIsSprinting ? SprintSpeed : NormalSpeed;
    }
}

void APDPlayerCharacter::Server_UseHealPotion_Implementation()
{
    if (!HasAuthority())
    {
        return;
    }

    APDPlayerState* PS = GetPlayerState<APDPlayerState>();

    if (!PS || PS->IsDead())
    {
        return;
    }

    // 체력 확인
    const float CurrentHealth = PS->GetCurrentHealth();
    const float MaxHealth = PS->GetMaxHealth();

    // 체력이 가득 찼다면 사용 불가
    if (CurrentHealth >= MaxHealth)
    {
        return;
    }

    // 인벤토리 확인
    UPDInventoryComponent* Inventory = PS->GetInventoryComponent();

    if (!IsValid(Inventory))
    {
        return;
    }

    // 회복약 데이터를 저장하는 테이블이 없어서 임시로 사용
    const FName HealPotionId = FName(TEXT("H01"));
    const int32 HealAmount = 1;
    const float HealValue = 30.0f;

    // 회복약 소비
    if (!Inventory->UseConsumeItem(HealPotionId, HealAmount))
    {
        return;
    }

    // 체력 회복
    PS->SetCurrentHealth(CurrentHealth + HealValue);
}

void APDPlayerCharacter::Server_EquipWeapon_Implementation(EWeaponSlot Slot)
{
    APDPlayerState* PDPlayerState = GetPlayerState<APDPlayerState>();

    if (!HasAuthority() || !PDPlayerState || PDPlayerState->IsDead() || bIsReloading)
    {
        return;
    }

    bIsFiring = false;
    GetWorld()->GetTimerManager().ClearTimer(FireTimerHandle);
    LastFireTime = -1.0f;

    if (!WeaponComponent)
    {
        return;
    }

    if (Slot == EWeaponSlot::Primary)
    {
        Multicast_PlayEquipPrimaryMontage();
        return;
    }
    else if (Slot == EWeaponSlot::Secondary)
    {
        Multicast_PlayEquipSecondaryMontage();
        return;
    }
}

void APDPlayerCharacter::Server_RevivePlayer_Implementation(APDPlayerCharacter* TargetCharacter)
{
    if (!IsValid(this) || !IsValid(TargetCharacter) || TargetCharacter == this)
    {
        return;
    }

    APDPlayerState* MyPlayerState = GetPlayerState<APDPlayerState>();
    APDPlayerState* TargetPlayerState = TargetCharacter->GetPlayerState<APDPlayerState>();

    if (!MyPlayerState || MyPlayerState->IsDead())
    {
        return;
    }

    if (!TargetPlayerState || !TargetPlayerState->IsDead())
    {
        return;
    }

    const float DistanceSquared = FVector::DistSquared(GetActorLocation(), TargetCharacter->GetActorLocation());

    if (DistanceSquared > FMath::Square(ReviveInteractionDistance))
    {
        return;
    }

    TargetPlayerState->SetCurrentHealth(TargetPlayerState->GetMaxHealth());
    TargetPlayerState->SetIsDead(false);
}
