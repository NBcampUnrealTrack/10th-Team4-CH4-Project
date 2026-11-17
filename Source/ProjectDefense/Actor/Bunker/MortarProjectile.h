
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MortarProjectile.generated.h"

class USphereComponent;
class UProjectileMovementComponent;
class UParticleSystem;

UCLASS()
class PROJECTDEFENSE_API AMortarProjectile : public AActor
{
	GENERATED_BODY()

public:
	AMortarProjectile();

protected:
	virtual void BeginPlay() override;

private:
	// 닿았을 때 폭발 함수
	UFUNCTION()
	void HandleImpact(const FHitResult& Hit);


private:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USphereComponent> Collision;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UProjectileMovementComponent> ProjectileMovement;

	// 폭발 반경
	UPROPERTY(EditDefaultsOnly, Category = "Mortar")
	float BlastRadius = 250.0f;

	// 폭발 시 몬스터에게 줄 대미지
	UPROPERTY(EditDefaultsOnly, Category = "Mortar")
	float MonsterDamage = 60.0f;

	// 폭발 시 플레이어에게 줄 대미지
	UPROPERTY(EditDefaultsOnly, Category = "Mortar")
	float PlayerDamage = 8.0f;

};
