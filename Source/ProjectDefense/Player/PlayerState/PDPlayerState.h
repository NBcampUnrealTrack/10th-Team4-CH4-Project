#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "Player/Weapon/PDWeaponTypes.h"
#include "PDPlayerState.generated.h"

// 체력 변경 알림
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(
	FOnPlayerHealthChanged,
	float, CurrentHealth,
	float, MaxHealth
);

// 골드 변경 알림
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
	FOnGoldChanged,
	int32, NewGold
);

// 이름 변경 알림
DECLARE_MULTICAST_DELEGATE(FOnPlayerNameChanged);

// 무기 변경 알림
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnWeaponChanged);

// 사망 상태 변경 알림
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
	FOnPlayerDeathChanged,
	bool, bIsDead
);

class UPDInventoryComponent;

UCLASS()
class PROJECTDEFENSE_API APDPlayerState : public APlayerState
{
	GENERATED_BODY()
	
public:
	APDPlayerState();

protected:
	virtual void BeginPlay() override;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// RepNotify
	UFUNCTION()
	void OnRep_CurrentHealth();

	UFUNCTION()
	void OnRep_Gold();

	UFUNCTION()
	void OnRep_PrimaryWeapon();

	UFUNCTION()
	void OnRep_EquippedWeaponSlot();

	UFUNCTION()
	void OnRep_IsDead();

	virtual void OnRep_PlayerName() override;

public:
	// 이름
	void SetPlayerName(const FString& NewPlayerName);

	FOnPlayerNameChanged OnPlayerNameChanged;

	// 체력
	UFUNCTION(BlueprintCallable, Category = "Player|Health")
	void SetCurrentHealth(float NewHealth);

	UFUNCTION(BlueprintPure, Category = "Player|Health")
	float GetCurrentHealth() const { return CurrentHealth; }

	UFUNCTION(BlueprintPure, Category = "Player|Health")
	float GetMaxHealth() const { return MaxHealth; }

	UPROPERTY(BlueprintAssignable, Category = "Player|Health")
	FOnPlayerHealthChanged OnHealthChanged;

	// 골드
	UFUNCTION(BlueprintCallable, Category = "Player|Gold")
	void SetGold(int32 NewGold);

	UFUNCTION(BlueprintCallable, Category = "Player|Gold")
	void AddGold(int32 Amount);

	bool TrySpendGold(int32 Amount);

	UFUNCTION(BlueprintPure, Category = "Player|Gold")
	int32 GetGold() const { return Gold; }

	UPROPERTY(BlueprintAssignable, Category = "Player|Gold")
	FOnGoldChanged OnGoldChanged;

	// 인벤토리
	UPDInventoryComponent* GetInventoryComponent() const;

	TArray<FName> GetOwnedWeaponIds() const;

	void InitializeDefaultInventory();

	// 사망 상태
	void SetIsDead(bool bNewIsDead);

	UFUNCTION(BlueprintPure, Category = "Player|State")
	bool IsDead() const { return bIsDead; }

	UPROPERTY(BlueprintAssignable, Category = "Player|State")
	FOnPlayerDeathChanged OnDeathChanged;

	// 무기
	void SetPrimaryWeapon(EWeaponType NewWeaponType, FName NewWeaponId);

	void SetEquippedWeaponSlot(EWeaponSlot NewSlot);

	EWeaponType GetPrimaryWeapon() const { return PrimaryWeapon; }

	EWeaponType GetSecondaryWeapon() const { return SecondaryWeapon; }

	FName GetPrimaryWeaponId() const { return PrimaryWeaponId; }

	FName GetSecondaryWeaponId() const { return SecondaryWeaponId; }

	UFUNCTION(BlueprintPure, Category = "Player|Weapon")
	EWeaponSlot GetEquippedWeaponSlot() const { return EquippedWeaponSlot; }

	UPROPERTY(BlueprintAssignable, Category = "Player|Weapon")
	FOnWeaponChanged OnWeaponChanged;

protected:
	// 인벤토리
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Player|Inventory")
	TObjectPtr<UPDInventoryComponent> InventoryComponent;

	// 사망 상태
	UPROPERTY(ReplicatedUsing = OnRep_IsDead, VisibleAnywhere, BlueprintReadOnly, Category = "Player|State")
	bool bIsDead = false;

private:
	// 체력
	UPROPERTY(ReplicatedUsing = OnRep_CurrentHealth, VisibleInstanceOnly, BlueprintReadOnly, Category = "Player|Health", meta = (AllowPrivateAccess = "true"))
	float CurrentHealth = 100.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Player|Health", meta = (AllowPrivateAccess = "true"))
	float MaxHealth = 100.f;

	// 골드
	UPROPERTY(ReplicatedUsing = OnRep_Gold, VisibleInstanceOnly, BlueprintReadOnly, Category = "Player|Gold", meta = (AllowPrivateAccess = "true"))
	int32 Gold = 0;

	// 무기
	UPROPERTY(ReplicatedUsing = OnRep_PrimaryWeapon, VisibleInstanceOnly, BlueprintReadOnly, Category = "Player|Weapon", meta = (AllowPrivateAccess = "true"))
	EWeaponType PrimaryWeapon = EWeaponType::None;

	UPROPERTY(Replicated, VisibleInstanceOnly, BlueprintReadOnly, Category = "Player|Weapon", meta = (AllowPrivateAccess = "true"))
	EWeaponType SecondaryWeapon = EWeaponType::Pistol;

	UPROPERTY(Replicated, VisibleInstanceOnly, BlueprintReadOnly, Category = "Player|Weapon", meta = (AllowPrivateAccess = "true"))
	FName PrimaryWeaponId = NAME_None;

	UPROPERTY(Replicated, VisibleInstanceOnly, BlueprintReadOnly, Category = "Player|Weapon", meta = (AllowPrivateAccess = "true"))
	FName SecondaryWeaponId = FName("Pistol");

	UPROPERTY(ReplicatedUsing = OnRep_EquippedWeaponSlot, VisibleInstanceOnly, BlueprintReadOnly, Category = "Player|Weapon", meta = (AllowPrivateAccess = "true"))
	EWeaponSlot EquippedWeaponSlot = EWeaponSlot::Secondary;
};
