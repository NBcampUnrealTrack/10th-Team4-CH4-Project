// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WeaponBase.generated.h"

class UNiagaraSystem;
class USceneComponent;
class USoundBase;
class USoundAttenuation;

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

	UPROPERTY()
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(EditAnywhere, Category = "Weapon|Effect")
	TObjectPtr<UNiagaraSystem> MuzzleFlashEffect;

	UPROPERTY(EditAnywhere, Category = "Weapon|Effect")
	TObjectPtr<USoundBase> FireSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Effect")
	TObjectPtr<USoundAttenuation> AttenuationSettings;

	UPROPERTY(EditAnywhere, Category = "Weapon|Effect")
	float FireSoundMultiplier = 0.5f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weapon|Effect")
	TObjectPtr<USceneComponent> MuzzleFlashPoint;

protected:
	void PlayMuzzleFlash();

	void PlayFireSound();
};
