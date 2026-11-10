#include "PDPlayerCharacter.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "EnhancedInputComponent.h"
#include "InputActionValue.h"
#include "Math/RotationMatrix.h"
#include "Player/PlayerController/PDPlayerController.h"
#include "Player/PlayerState/PDPlayerState.h"
#include "Player/Weapon/PDWeaponComponent.h"
#include "DrawDebugHelpers.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"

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

	// 1인칭 손 Mesh
	FPHands = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("FPHands"));
	FPHands->SetupAttachment(FPCamera);
	FPHands->SetOnlyOwnerSee(true);
	FPHands->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	FPHands->SetCastShadow(false);

	// 전신 Mesh 숨김
	GetMesh()->SetOwnerNoSee(true);

    // 무기 컴포넌트 초기화
    WeaponComponent = CreateDefaultSubobject<UPDWeaponComponent>(TEXT("WeaponComponent"));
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

    if (!PS)
    {
        return 0.f;
    }

    const float CurrentHealth = PS->GetCurrentHealth();
    PS->SetCurrentHealth(CurrentHealth - ActualDamage);

    Multicast_PlayHitReact();

    return ActualDamage;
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

void APDPlayerCharacter::HandleEquipSecondaryNotify()
{
    // 서버에서만 작동
    if (!HasAuthority() || !WeaponComponent)
    {
        return;
    }

    WeaponComponent->EquipWeapon(EWeaponSlot::Secondary);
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

void APDPlayerCharacter::PossessedBy(AController* NewController)
{
    Super::PossessedBy(NewController);

    if (!HasAuthority() || !WeaponComponent)
    {
        return;
    }

    APDPlayerState* PDPlayerState = Cast<APDPlayerState>(GetPlayerState());

    if (!PDPlayerState)
    {
        return;
    }

    // 인벤토리 초기화
    PDPlayerState->InitializeDefaultInventory();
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
}

void APDPlayerCharacter::Move(const FInputActionValue& Value)
{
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
    APDPlayerController* PC = Cast<APDPlayerController>(GetController());

    // PauseMenu가 열려 있으면 입력 무시
    if (PC && PC->IsPauseMenuOpen())
    {
        return;
    }

    Server_Attack();
}

void APDPlayerCharacter::EquipPrimary(const FInputActionValue& Value)
{
    APDPlayerController* PC = Cast<APDPlayerController>(GetController());

    // Pause Menu가 열려 있으면 입력 무시
    if (PC && PC->IsPauseMenuOpen())
    {
        return;
    }

    Server_EquipWeapon(EWeaponSlot::Primary);
}

void APDPlayerCharacter::EquipSecondary(const FInputActionValue& Value)
{
    APDPlayerController* PC = Cast<APDPlayerController>(GetController());

    // Pause Menu가 열려 있으면 입력 무시
    if (PC && PC->IsPauseMenuOpen())
    {
        return;
    }

    Server_EquipWeapon(EWeaponSlot::Secondary);
}

void APDPlayerCharacter::StartJump(const FInputActionValue& Value)
{
    Jump();
}

void APDPlayerCharacter::StopJump(const FInputActionValue& Value)
{
    StopJumping();
}

void APDPlayerCharacter::StartSprint(const FInputActionValue& Value)
{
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

void APDPlayerCharacter::Server_Attack_Implementation()
{
    // 서버에서만 작동
    if (!HasAuthority())
    {
        return;
    }

    APDPlayerState* PDPlayerState = GetPlayerState<APDPlayerState>();

    if (!PDPlayerState)
    {
        return;
    }

    if (PDPlayerState->GetEquippedWeaponSlot() == EWeaponSlot::Primary)
    {
        // 추후 구현
    }
    else if (PDPlayerState->GetEquippedWeaponSlot() == EWeaponSlot::Secondary)
    {
        Multicast_PlaySecondaryFireMontage();
    }

    // Line Trace 설정
    FVector Start = FPCamera->GetComponentLocation();
    FRotator AimRotation = GetBaseAimRotation();
    FVector Forward = AimRotation.Vector();
    float AttackRange = 2000.f; // 공격 사거리 (임시) * 무기 액터에서 값을 가져와야 함
    FVector End = Start + (Forward * AttackRange);

    FHitResult HitResult;

    FCollisionQueryParams Params;
    Params.AddIgnoredActor(this);

    // Line Trace (무기에 따라 달라질 수 있음)
    bool bHit = GetWorld()->LineTraceSingleByChannel(
        HitResult,
        Start,
        End,
        ECC_Visibility,
        Params
    );
    DrawDebugLine(GetWorld(), Start, End, bHit ? FColor::Green : FColor::Red, false, 2.f, 0, 1.f);

    if (!bHit)
    {
        return;
    }

    // 피격 대상
    AActor* HitActor = HitResult.GetActor();

    if (!HitActor || !HitActor->ActorHasTag(FName("Monster")))
    {
        return;
    }

	float Damage = 20.f; // 공격력 (임시) * 무기 액터에서 값을 가져와야 함
    AController* InstigatorController = GetController();
    UGameplayStatics::ApplyPointDamage(
        HitActor,
        Damage,
        Forward,
        HitResult,
        InstigatorController,
        this,
        nullptr
    );
}

void APDPlayerCharacter::Server_SetSprinting_Implementation(bool bIsSprinting)
{
    if (UCharacterMovementComponent* Movement = GetCharacterMovement())
    {
        Movement->MaxWalkSpeed = bIsSprinting ? SprintSpeed : NormalSpeed;
    }
}

void APDPlayerCharacter::Server_EquipWeapon_Implementation(EWeaponSlot Slot)
{
    if (!WeaponComponent)
    {
        return;
    }

    if (Slot == EWeaponSlot::Primary)
    {
        WeaponComponent->EquipWeapon(Slot);
    }
    // 보조무기 장착
    else if (Slot == EWeaponSlot::Secondary)
    {
        Multicast_PlayEquipSecondaryMontage();
        return;
    }
}
