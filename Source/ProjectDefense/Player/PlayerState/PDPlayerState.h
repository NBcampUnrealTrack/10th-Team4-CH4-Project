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

UCLASS()
class PROJECTDEFENSE_API APDPlayerState : public APlayerState
{
	GENERATED_BODY()
	
public:
	APDPlayerState();

protected:
	virtual void BeginPlay() override;

	// 현재 체력 변경 시 클라이언트에서 호출되는 함수
	UFUNCTION()
	void OnRep_CurrentHealth();

	// Replication 등록 함수
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

public:
	// 현재 체력을 변경하는 함수 (서버 전용)
	UFUNCTION(BlueprintCallable, Category = "Player|Health")
	void SetCurrentHealth(float NewHealth);

	// 현재 체력을 반환하는 함수
	UFUNCTION(BlueprintCallable, Category = "Player|Health")
	float GetCurrentHealth() const { return CurrentHealth; }

	// 최대 체력을 반환하는 함수
	UFUNCTION(BlueprintCallable, Category = "Player|Health")
	float GetMaxHealth() const { return MaxHealth; }

	// 체력 변경을 알리는 함수
	UPROPERTY(BlueprintAssignable, Category = "Player|Health")
	FOnPlayerHealthChanged OnHealthChanged;

private:
	// 현재 체력 (Replication)
	UPROPERTY(ReplicatedUsing = OnRep_CurrentHealth, VisibleInstanceOnly, BlueprintReadOnly, Category = "Player|Health", meta = (AllowPrivateAccess = "true"))
	float CurrentHealth = 100.f;

	// 최대 체력
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Player|Health", meta = (AllowPrivateAccess = "true"))
	float MaxHealth = 100.f;
};
