#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "PDPlayerState.generated.h"

// 체력 변경 알림 델리게이트 선언
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(
	FOnPlayerHealthChanged,
	float, CurrentHealth,
	float, MaxHealth
);

// 골드 변경 알림 델리게이트 선언
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
	FOnGoldChanged,
	int32, NewGold
);

UCLASS()
class PROJECTDEFENSE_API APDPlayerState : public APlayerState
{
	GENERATED_BODY()
	
public:
	APDPlayerState();

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void OnRep_CurrentHealth();

	UFUNCTION()
	void OnRep_Gold();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

public:
	// 현재 체력 변경 함수 (서버 전용)
	UFUNCTION(BlueprintCallable, Category = "Player|Health")
	void SetCurrentHealth(float NewHealth);

	// 현재 체력 반환 함수
	UFUNCTION(BlueprintCallable, Category = "Player|Health")
	float GetCurrentHealth() const { return CurrentHealth; }

	// 최대 체력 반환 함수
	UFUNCTION(BlueprintCallable, Category = "Player|Health")
	float GetMaxHealth() const { return MaxHealth; }

	// 체력 변경 알림 함수
	UPROPERTY(BlueprintAssignable, Category = "Player|Health")
	FOnPlayerHealthChanged OnHealthChanged;

	// 골드 설정 함수 (서버 전용)
	UFUNCTION(BlueprintCallable, Category = "Player|Gold")
	void SetGold(int32 NewGold);

	// 골드 변경 함수 (서버 전용)
	UFUNCTION(BlueprintCallable, Category = "Player|Gold")
	void AddGold(int32 Amount);

	// 골드 반환 함수
	UFUNCTION(BlueprintPure, Category = "Player|Gold")
	int32 GetGold() const { return Gold; }

	// 골드 변경 알림 함수
	UPROPERTY(BlueprintAssignable, Category = "Player|Gold")
	FOnGoldChanged OnGoldChanged;

private:
	// 현재 체력 (Replication)
	UPROPERTY(ReplicatedUsing = OnRep_CurrentHealth, VisibleInstanceOnly, BlueprintReadOnly, Category = "Player|Health", meta = (AllowPrivateAccess = "true"))
	float CurrentHealth = 100.f;

	// 최대 체력
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Player|Health", meta = (AllowPrivateAccess = "true"))
	float MaxHealth = 100.f;

	// 골드 (Replication)
	UPROPERTY(ReplicatedUsing = OnRep_Gold, VisibleInstanceOnly, BlueprintReadOnly, Category = "Player|Gold", meta = (AllowPrivateAccess = "true"))
	int32 Gold = 0;
};
