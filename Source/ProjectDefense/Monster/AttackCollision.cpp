// Fill out your copyright notice in the Description page of Project Settings.


#include "AttackCollision.h"

#include <ThirdParty/ShaderConductor/ShaderConductor/External/DirectXShaderCompiler/include/dxc/DXIL/DxilConstants.h>

#include "Kismet/GameplayStatics.h"


// Sets default values
AAttackCollision::AAttackCollision()
{
	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
}

void AAttackCollision::BeginPlay()
{
	Super::BeginPlay();
	
	if (!HasAuthority())
	{
		return;
	}
	
	GetWorld()->GetTimerManager().SetTimer(
		DestroyTimerHandle
		, this
		, &AAttackCollision::OnTimedDestroy
		, AutoDestroyDelay);
	
}

void AAttackCollision::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
	
	if (!HasAuthority())
	{
		return;
	}
	
	GetWorld()->GetTimerManager().ClearTimer(DestroyTimerHandle);
}

void AAttackCollision::OnTimedDestroy()
{
	if (!HasAuthority())
	{
		return;
	}
	
	if (IsPendingKillPending())
	{
		return;
	}

	Destroy();
}

void AAttackCollision::SetDamage(float NewDamage)
{
	Damage = NewDamage;
}

void AAttackCollision::OnOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
                                      UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!HasAuthority())
	{
		return;
	}
	
	if (IsPendingKillPending() )
	{
		return;
	}
	
	bool FindTag = false;
	for (FName Tag : TargetTags)
	{
		if (OtherActor->ActorHasTag(Tag))
		{
			FindTag = true;
			break;
		}
	}
	
	if (!FindTag)
	{
		return;
	}
	
	UGameplayStatics::ApplyDamage(
		OtherActor
		, Damage
		, GetInstigatorController()
		, this
		, nullptr);
	
	Destroy();
}
