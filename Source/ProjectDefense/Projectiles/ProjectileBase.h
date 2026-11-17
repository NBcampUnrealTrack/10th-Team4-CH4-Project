// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ProjectileBase.generated.h"

class UProjectilePoolSubsystem;

UCLASS()
class PROJECTDEFENSE_API AProjectileBase : public AActor
{
	GENERATED_BODY()

public:
	// Sets default values for this actor's properties
	AProjectileBase();

	void SetAttackInfo(AController* InInstigator, AActor* InOwner);
	
	// Called every frame
	virtual void Tick(float DeltaTime) override;
	
	UFUNCTION(BlueprintCallable, Category="===Projectile===")
	virtual void OnOverlapBegin(
		UPrimitiveComponent* OverlappedComp,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult
	);
	
	void SetWakeTime(float NewWakeTime);
protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	
	
protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="===Projectile===")
	float Speed = 1000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="===Projectile===")
	float Damage = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="===Projectile===")
	float LifeTime = 5.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="===Projectile===")
	TArray<FName> TargetTags;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="===Projectile===")
	float WakeTime;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="===Projectile===")
	TObjectPtr<AController> CausedController;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="===Projectile===")
	TObjectPtr<AActor> CausedActor;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="===Projectile===")
	TObjectPtr<UProjectilePoolSubsystem> ProjectilePoolSubsystem;
};
