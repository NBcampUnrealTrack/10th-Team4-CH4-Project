#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Player/Weapon/PDWeaponTypes.h"
#include "Interaction/AliveStateInterface.h"
#include "PDPlayerCharacter.generated.h"

// 전방 선언
struct FInputActionValue;
class UCameraComponent;
class USkeletalMeshComponent;
class UInputAction;
class UPDWeaponComponent;
class UAnimMontage;
class UPDRevivePromptWidget;

UCLASS()
class PROJECTDEFENSE_API APDPlayerCharacter : public ACharacter, public IAliveStateInterface
{
	GENERATED_BODY()

public:
	APDPlayerCharacter();

	virtual void BeginPlay() override;

	virtual void OnRep_PlayerState() override;

	virtual float TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	
	UFUNCTION(BlueprintPure, Category = "Player|State")
	bool CanPlayerAct() const;

	bool CanUseCombatInput() const;

	void StopFiring();

	bool CanFire() const;

	bool IsReloading() const { return bIsReloading; }

	UFUNCTION(BlueprintPure, Category = "Player|Animation")
	bool IsPlayerDead() const;

	UFUNCTION(NetMulticast, Unreliable)
	void Multicast_PlayHitReact();

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_PlayEquipPrimaryMontage();

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_PlayEquipSecondaryMontage();

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_PlayPrimaryFireMontage();

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_PlaySecondaryFireMontage();

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_PlayReloadMontage(EWeaponType WeaponType);

	UPDWeaponComponent* GetWeaponComponent() const { return WeaponComponent; }

	float GetReloadProgress() const;

	UFUNCTION(BlueprintPure, Category = "Player|Animation")
	int32 GetDeathMontageIndex() const { return DeathMontageIndex; }

	UFUNCTION(Client, Reliable)
	void Client_ShowHeadOnDeath();

	UFUNCTION(Client, Reliable)
	void Client_RestoreCameraOnRevive();

public:
	// IAliveStateInterface을(를) 통해 상속됨
	virtual bool IsAlive() override;

protected:
	virtual void PossessedBy(AController* NewController) override;
	virtual void OnRep_Controller() override;

	virtual void Tick(float DeltaTime) override;

	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	void Move(const FInputActionValue& Value);

	void Look(const FInputActionValue& Value);

	void Attack(const FInputActionValue& Value);

	void StopAttack();

	void EquipPrimary(const FInputActionValue& Value);

	void EquipSecondary(const FInputActionValue& Value);

	void StartJump(const FInputActionValue& Value);

	void StopJump(const FInputActionValue& Value);

	void StartSprint(const FInputActionValue& Value);

	void StopSprint(const FInputActionValue& Value);

	void UseHealPotion(const FInputActionValue& Value);

	void UseMortar(const FInputActionValue& Value);

	void Reload(const FInputActionValue& Value);

	void Revive(const FInputActionValue& Value);

	void Spectate(const FInputActionValue& Value);

	void FinishReload();

	bool FireOnce();

	bool FireShotgun();

	bool FireSingleTrace(const FVector& Start, const FVector& Direction);

	void HandleAutoFire();

	void CreateRevivePromptWidget();

	UFUNCTION(Server, Reliable)
	void Server_Reload();

	UFUNCTION(Server, Reliable)
	void Server_Attack();

	UFUNCTION(Server, Reliable)
	void Server_StopAttack();

	UFUNCTION(Server, Reliable)
	void Server_SetSprinting(bool bIsSprinting);

	UFUNCTION(Server, Reliable)
	void Server_UseHealPotion();

	UFUNCTION(Server, Reliable)
	void Server_EquipWeapon(EWeaponSlot Slot);

	UFUNCTION(Server, Reliable)
	void Server_RevivePlayer(APDPlayerCharacter* TargetCharacter);

	UFUNCTION(BlueprintCallable, Category = "Player|Animation")
	void HandleEquipPrimaryNotify();

	UFUNCTION(BlueprintCallable, Category = "Player|Animation")
	void HandleEquipSecondaryNotify();

	UFUNCTION()
	void HandleWeaponChanged();

	void UpdateCameraForEquippedWeapon();

	// 관전 대상 사망 시 다음 생존 플레이어로 전환
	void HandleSpectatedPlayerDeath();

	UFUNCTION()
	void OnPlayerDeathStateChanged(bool bIsDead);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	void UpdateNearbyReviveTarget();

public:
	// 무기 장착
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Player|Animation")
	TObjectPtr<UAnimMontage> EquipPrimaryMontage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Player|Animation")
	TObjectPtr<UAnimMontage> EquipSecondaryMontage;

	// 발사
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Player|Animation")
	TArray<TObjectPtr<UAnimMontage>> PrimaryFireMontages;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Player|Animation")
	TObjectPtr<UAnimMontage> SecondaryFireMontage;

	// 피격
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Player|Animation")
	TObjectPtr<UAnimMontage> PrimaryHitReactMontage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Player|Animation")
	TObjectPtr<UAnimMontage> SecondaryHitReactMontage;

	// 재장전
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Player|Animation")
	TObjectPtr<UAnimMontage> PistolReloadMontage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Player|Animation")
	TObjectPtr<UAnimMontage> AssaultRifleReloadMontage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Player|Animation")
	TObjectPtr<UAnimMontage> ShotgunReloadMontage;

protected:
	// 1인칭 카메라
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Player|Camera")
	TObjectPtr<UCameraComponent> FPCamera;

	// 무기별 카메라 위치
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Player|Camera")
	FVector PrimaryCameraLocation = FVector(25.f, 10.f, 65.f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Player|Camera")
	FVector SecondaryCameraLocation = FVector(25.f, 10.f, 60.f);

	// 머리 Mesh
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Player|Mesh")
	TObjectPtr<USkeletalMeshComponent> HeadMesh;
	
	// WASD 이동
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Player|Input")
	TObjectPtr<UInputAction> MoveAction;

	// 마우스 XY축 시점 이동
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Player|Input")
	TObjectPtr<UInputAction> LookAction;

	// 점프
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Player|Input")
	TObjectPtr<UInputAction> JumpAction;

	// 달리기
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Player|Input")
	TObjectPtr<UInputAction> SprintAction;

	// 회복약 사용
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Player|Input")
	TObjectPtr<UInputAction> UseHealPotionAction;

	// 재장전
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Player|Input")
	TObjectPtr<UInputAction> ReloadAction;

	// 공격
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Player|Input")
	TObjectPtr<UInputAction> AttackAction;

	// 주무기 장착
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Player|Input")
	TObjectPtr<UInputAction> EquipPrimaryAction;

	// 보조무기 장착
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Player|Input")
	TObjectPtr<UInputAction> EquipSecondaryAction;

	// 박격포 발사
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Player|Input")
	TObjectPtr<UInputAction> MortarAction;

	// 사망한 플레이어 부활
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Player|Input")
	TObjectPtr<UInputAction> ReviveAction;

	// 관전 대상 전환
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Player|Input")
	TObjectPtr<UInputAction> SpectateAction;

	// 무기 컴포넌트
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Player|Weapon")
	TObjectPtr<UPDWeaponComponent> WeaponComponent;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Player|Movement")
	float NormalSpeed = 600.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Player|Movement")
	float SprintSpeed = 800.0f;

	// 발사
	bool bIsFiring = false;

	FTimerHandle FireTimerHandle;

	float LastFireTime = -1.0f;

	// 재장전
	UPROPERTY(Replicated)
	bool bIsReloading = false;

	UPROPERTY(Replicated)
	float ReloadStartServerTime = 0.0f;

	UPROPERTY(Replicated)
	float ReloadDuration = 0.0f;

	FTimerHandle ReloadTimerHandle;

	// 사망 애니메이션 인덱스
	UPROPERTY(Replicated)
	int32 DeathMontageIndex = INDEX_NONE;

	// 부활 안내 UI 클래스
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Player|UI")
	TSubclassOf<UPDRevivePromptWidget> RevivePromptWidgetClass;

	// 생성된 부활 안내 UI
	UPROPERTY()
	TObjectPtr<UPDRevivePromptWidget> RevivePromptWidget;

private:
	FTimerHandle ReviveSearchTimerHandle;
	TWeakObjectPtr<APDPlayerCharacter> CurrentReviveTarget;

	// 부활 상호작용 거리
	UPROPERTY(EditDefaultsOnly, Category = "Player|Interaction")
	float ReviveInteractionDistance = 250.0f;
};
