// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WeaponBase.generated.h"

UCLASS()
class PROJECTDEFENSE_API AWeaponBase : public AActor
{
	GENERATED_BODY()
	
public:	
	AWeaponBase();

public:
	virtual void DoFire();

protected:
	UPROPERTY(EditAnywhere)
	int32 Damage = 10;

	UPROPERTY(EditAnywhere)
	float Range = 100.f;

	UPROPERTY(EditAnywhere)
	float FireRate = 10.f;

	UPROPERTY(EditAnywhere)
	int32 Pellet = 1;

	UPROPERTY(EditAnywhere)
	int32 MagazineSize = 1;

	UPROPERTY(EditAnywhere)
	float ReloadTime = 5.f;
};
