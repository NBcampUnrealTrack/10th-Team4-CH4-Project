// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WeaponBase.generated.h"

class UNiagaraSystem;
class USceneComponent;
class USoundBase;

UCLASS()
class PROJECTDEFENSE_API AWeaponBase : public AActor
{
	GENERATED_BODY()
	
public:	
	AWeaponBase();

public:
	UFUNCTION(NetMulticast, Unreliable)
	virtual void DoFire();

protected:
	UPROPERTY(EditAnywhere, Category = "Weapon|Attribute")
	int32 Damage = 10;

	UPROPERTY(EditAnywhere, Category = "Weapon|Attribute")
	float Range = 100.f;

	UPROPERTY(EditAnywhere, Category = "Weapon|Attribute")
	float FireRate = 10.f;

	UPROPERTY(EditAnywhere, Category = "Weapon|Attribute")
	int32 Pellet = 1;

	UPROPERTY(EditAnywhere, Category = "Weapon|Attribute")
	int32 MagazineSize = 1;

	UPROPERTY(EditAnywhere, Category = "Weapon|Attribute")
	float ReloadTime = 5.f;

	UPROPERTY()
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(EditAnywhere, Category = "Weapon|Effect")
	TObjectPtr<UNiagaraSystem> MuzzleFlashEffect;

	UPROPERTY(EditAnywhere, Category = "Weapon|Effect")
	TObjectPtr<USoundBase> FireSound;

	UPROPERTY(EditAnywhere, Category = "Weapon|Effect")
	float FireSoundMultiplier = 0.5f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weapon|Effect")
	TObjectPtr<USceneComponent> MuzzleFlashPoint;

protected:
	void PlayMuzzleFlash();

	void PlayFireSound();
};
