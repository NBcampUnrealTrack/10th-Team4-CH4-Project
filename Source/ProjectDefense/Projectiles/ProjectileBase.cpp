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
	
	FVector NewLocation = GetActorLocation() + (GetActorForwardVector() * Speed * DeltaTime);
	SetActorLocation(NewLocation);
	
	JLog("NewLocation = %s", *NewLocation.ToString());
	
	if (GetWorld()->GetTimeSeconds() - WakeTime >= LifeTime)
	{
		ProjectilePoolSubsystem->Return(this);
	}
}

void AProjectileBase::OnOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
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
			ProjectilePoolSubsystem->Return(this);
			break;
		}
	}
}

void AProjectileBase::SetWakeTime(float NewWakeTime)
{
	WakeTime = NewWakeTime;
}

