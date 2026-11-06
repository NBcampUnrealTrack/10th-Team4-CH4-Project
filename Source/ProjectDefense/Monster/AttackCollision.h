// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AttackCollision.generated.h"

UCLASS()
class PROJECTDEFENSE_API AAttackCollision : public AActor
{
	GENERATED_BODY()

public:
	// Sets default values for this actor's properties
	AAttackCollision();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	void OnTimedDestroy();
	
	void SetDamage(float NewDamage);
	
	UFUNCTION(BlueprintCallable)
	void OnOverlapBegin(
		UPrimitiveComponent* OverlappedComp, 
		AActor* OtherActor, 
		UPrimitiveComponent* OtherComp, 
		int32 OtherBodyIndex, 
		bool bFromSweep, 
		const FHitResult& SweepResult
	);
	
protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "===Attack===")
	TArray<FName> TargetTags;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "===Attack===")
	float Damage;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "===Attack===")
	float AutoDestroyDelay;
	
	FTimerHandle DestroyTimerHandle;
};
