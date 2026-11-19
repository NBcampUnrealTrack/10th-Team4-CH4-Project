// Fill out your copyright notice in the Description page of Project Settings.


#include "Actor/Weapon/WeaponBase.h"

#include "Components/SceneComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Net/UnrealNetwork.h"

AWeaponBase::AWeaponBase()
{
	PrimaryActorTick.bCanEverTick = false;

    bReplicates = true;

    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
    SetRootComponent(SceneRoot);

	MuzzleFlashPoint = CreateDefaultSubobject<USceneComponent>(TEXT("MuzzleFlashPoint"));
    MuzzleFlashPoint->SetupAttachment(SceneRoot);

}

void AWeaponBase::DoFire_Implementation()
{
    PlayMuzzleFlash();
    PlayFireSound();
}

void AWeaponBase::PlayMuzzleFlash()
{
    if (!MuzzleFlashEffect || !MuzzleFlashPoint) return;

    UNiagaraFunctionLibrary::SpawnSystemAttached(
        MuzzleFlashEffect,
        MuzzleFlashPoint,
        NAME_None,
        FVector::ZeroVector,
        FRotator::ZeroRotator,
        EAttachLocation::SnapToTarget,
        true
    );
}

void AWeaponBase::PlayFireSound()
{
    if (!FireSound || !MuzzleFlashPoint) return;

    UGameplayStatics::PlaySoundAtLocation(
        this,
        FireSound,
        GetActorLocation(),
        FireSoundMultiplier,
        1.0f,
        0.0f,
        AttenuationSettings
    );
    
}

