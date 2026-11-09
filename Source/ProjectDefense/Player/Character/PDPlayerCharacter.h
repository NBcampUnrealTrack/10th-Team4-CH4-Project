#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Player/Weapon/PDWeaponTypes.h"
#include "PDPlayerCharacter.generated.h"

// 전방 선언
struct FInputActionValue;
class UCameraComponent;
class USkeletalMeshComponent;
class UInputAction;
class UPDWeaponComponent;

UCLASS()
class PROJECTDEFENSE_API APDPlayerCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	APDPlayerCharacter();

	UPDWeaponComponent* GetWeaponComponent() const { return WeaponComponent; }

protected:
	virtual void PossessedBy(AController* NewController) override;

	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	void Move(const FInputActionValue& Value);

	void Look(const FInputActionValue& Value);

	void Attack(const FInputActionValue& Value);

	void EquipPrimary(const FInputActionValue& Value);

	void EquipSecondary(const FInputActionValue& Value);

	UFUNCTION(Server, Reliable)
	void Server_Attack();

	UFUNCTION(Server, Reliable)
	void Server_EquipWeapon(EWeaponSlot Slot);

protected:
	// 1인칭 카메라
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Player|Camera")
	TObjectPtr<UCameraComponent> FPCamera;

	// 1인칭 손 Mesh
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Player|Mesh")
	TObjectPtr<USkeletalMeshComponent> FPHands;
	
	// WASD 이동
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Player|Input")
	TObjectPtr<UInputAction> MoveAction;

	// 마우스 XY축 시점 이동
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Player|Input")
	TObjectPtr<UInputAction> LookAction;

	// 공격
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Player|Input")
	TObjectPtr<UInputAction> AttackAction;

	// 주무기 장착
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Player|Input")
	TObjectPtr<UInputAction> EquipPrimaryAction;

	// 보조무기 장착
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Player|Input")
	TObjectPtr<UInputAction> EquipSecondaryAction;

	// 무기 컴포넌트
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Player|Weapon")
	TObjectPtr<UPDWeaponComponent> WeaponComponent;
};
