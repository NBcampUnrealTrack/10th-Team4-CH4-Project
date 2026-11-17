// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "PDMonsterCharacter.generated.h"

class UStatComponent;
class AMonsterSpawner;

UENUM(Blueprintable)
enum class EMonsterState : uint8
{
	Idle,
	Run,
	Attack,
	Death
};

UCLASS(Blueprintable)
class PROJECTDEFENSE_API APDMonsterCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	// Sets default values for this character's properties
	APDMonsterCharacter();

	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, class AController* EventInstigator, AActor* DamageCauser) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	void SetMonsterState(EMonsterState NewState);
	EMonsterState GetMonsterState() const;
	int RollDropCoin() const;

	void TryToDestroy();
	const FDataTableRowHandle& GetMonsterDataTableRowHandle() const;
	
	void SetAttackTarget(AActor* NewTarget);
	AActor* GetAttackTarget() const;
	
protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Replicated, Category = "===Monster===|Components")
	TObjectPtr<UStatComponent> StatComponent;

	UPROPERTY(EditAnywhere, Replicated, BlueprintReadOnly, Category = "===Monster===")
	EMonsterState MonsterState;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "===Monster===")
	float DestroyDelay;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "===Monster===|")
	int DropMinCoin;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "===Monster===|")
	int DropMaxCoin;


	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "===Monster===")
	FDataTableRowHandle MonsterDataTableRowHandle;

	FTimerHandle DestroyTimerHandle;
	bool IsPendingDestroy = false;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Replicated, Category = "===Monster===")
	TObjectPtr<AActor> AttackTarget;

	// ----- Object Pool ---------
public:
	void InitializeForPool(AMonsterSpawner* Spawner);
	void PrepareForReuse(const FTransform& SpawnTransform);
	void ActivateFromPool();
	void DeactivateForPool();

private:
	UFUNCTION()
	void OnRep_IsInPool();
	void ApplyPoolState();

private:
	FName AliveCapsuleCollisionProfile = NAME_None;

	TWeakObjectPtr<AMonsterSpawner> PoolSpawner;

	UPROPERTY(ReplicatedUsing = OnRep_IsInPool)
	bool bIsInPool = false;
	// ---------------------------
};
