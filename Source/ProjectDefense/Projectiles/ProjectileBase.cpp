// Fill out your copyright notice in the Description page of Project Settings.


#include "ProjectileBase.h"

#include "JUtility.h"
#include "Kismet/GameplayStatics.h"
#include "Pools/ProjectilePool.h"


// Sets default values
AProjectileBase::AProjectileBase()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
}

void AProjectileBase::SetAttackInfo(AController* InInstigator, AActor* InOwner)
{
	CausedController = InInstigator;
	CausedActor = InOwner;
}

// Called when the game starts or when spawned
void AProjectileBase::BeginPlay()
{
	Super::BeginPlay();
	ProjectilePoolSubsystem = GetWorld()->GetSubsystem<UProjectilePoolSubsystem>();
	JASSERT(nullptr != ProjectilePoolSubsystem, "ProjectilePoolSubsystem is null");
}

// Called every frame
void AProjectileBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	
	// JLog("Tick %s, Enabled=%d, Registered=%d",
	// 	*GetName(),
	// 	IsActorTickEnabled(),
	// 	PrimaryActorTick.IsTickFunctionRegistered());
	// JLog("%s Tick!, Position: %s"
	// 	, *GetName()
	// 	, *GetActorLocation().ToString());	
	
	FVector NewLocation = GetActorLocation() + (GetActorForwardVector() * Speed * DeltaTime);
	SetActorLocation(NewLocation);
	
	//JLog("NewLocation = %s", *NewLocation.ToString());
	
	if (GetWorld()->GetTimeSeconds() - WakeTime >= LifeTime)
	{
		// JLog("Projectile %s has exceeded its lifetime. Returning to pool."
		// 	, *GetName());
		ProjectilePoolSubsystem->Return(this);
	}
}

void AProjectileBase::OnOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	
	// JLog("Projectile %s overlapped position : %s"
	// 	, *GetName()
	// 	, *GetActorLocation().ToString());
	if (!IsValid(OtherActor))
	{
		return;
	}

	// Check if the OtherActor has any of the TargetTags
	for (const FName& Tag : TargetTags)
	{
		if (OtherActor->ActorHasTag(Tag))
		{
			// Apply damage or any other logic here
			UGameplayStatics::ApplyDamage(OtherActor, Damage, GetInstigatorController(), this, nullptr);
			
			// JLog("Projectile %s hit %s with tag %s. Applying %f damage."
			// 	, *GetName()
			// 	, *OtherActor->GetName()
			// 	, *Tag.ToString()
			// 	, Damage);
			ProjectilePoolSubsystem->Return(this);
			break;
		}
	}
}

void AProjectileBase::SetWakeTime(float NewWakeTime)
{
	WakeTime = NewWakeTime;
}

