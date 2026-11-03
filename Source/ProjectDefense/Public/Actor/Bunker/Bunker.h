// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Bunker.generated.h"

DECLARE_MULTICAST_DELEGATE(FOnDamaged)
DECLARE_MULTICAST_DELEGATE(FOnFixed)

class USceneComponent;
class UBoxComponent;

UCLASS()
class PROJECTDEFENSE_API ABunker : public AActor
{
	GENERATED_BODY()
	
public:	
	ABunker();

public:
	FOnDamaged OnDamaged;
	FOnFixed OnFixed;

protected:
	virtual void BeginPlay() override;

protected:

	UPROPERTY(EditAnywhere)
	TObjectPtr<USceneComponent> Scene;

	UPROPERTY(EditAnywhere)
	TObjectPtr<UBoxComponent> Box;

protected:

	UFUNCTION()
	void OnOverlapBegin(
		UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
		bool bFromSweep, const FHitResult& SweepResult);

};
