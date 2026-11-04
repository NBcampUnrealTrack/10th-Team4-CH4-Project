#include "PDPlayerCharacter.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "EnhancedInputComponent.h"
#include "InputActionValue.h"
#include "Math/RotationMatrix.h"
#include "Player/Weapon/PDWeaponTypes.h"
#include "Player/Weapon/PDWeaponComponent.h"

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
    // 무기 액터의 공격 함수 호출
}

void APDPlayerCharacter::EquipPrimary(const FInputActionValue& Value)
{
    Server_EquipWeapon(EWeaponSlot::Primary);
}

void APDPlayerCharacter::EquipSecondary(const FInputActionValue& Value)
{
    Server_EquipWeapon(EWeaponSlot::Secondary);
}

void APDPlayerCharacter::Server_EquipWeapon_Implementation(EWeaponSlot Slot)
{
    if (!WeaponComponent)
    {
        return;
    }

    WeaponComponent->EquipWeapon(Slot);
}
