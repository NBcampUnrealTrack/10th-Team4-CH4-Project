// Fill out your copyright notice in the Description page of Project Settings.


#include "OnProjectileSpawnNotify.h"

#include "AIController.h"
#include "JUtility.h"
#include "NiagaraTypes.h"
#include "Monster/Character/PDMonsterCharacter.h"
#include "Pools/ProjectilePool.h"
#include "Projectiles/ProjectileBase.h"

void UOnProjectileSpawnNotify::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);
	
	if (!MeshComp->GetWorld()->IsGameWorld())
	{		
		return;
	}
	
	if (!MeshComp->GetOwner()->HasAuthority())
	{
		return;
	}
	
	APDMonsterCharacter* Monster = Cast<APDMonsterCharacter>(MeshComp->GetOwner());
	JASSERT(IsValid(Monster), "Owner is not a valid APDMonsterCharacter");
	
	AActor* Target = Monster->GetAttackTarget();
	JASSERT(IsValid(Target), "Monster does not have a valid attack target");
	
	APawn* OwnerPawn = Cast<APawn>(MeshComp->GetOwner());
	JASSERT(IsValid(OwnerPawn), "Owner is not a valid APawn");
	
	AAIController* OwnerController = Cast<AAIController>(OwnerPawn->GetController());
	JASSERT(IsValid(OwnerController), "Owner does not have a valid AAIController");
	
	FTransform SpawnTransform = MeshComp->GetSocketTransform(SpawnSocketName, RTS_World);
	
	UProjectilePoolSubsystem* ProjectilePool = MeshComp->GetWorld()->GetSubsystem<UProjectilePoolSubsystem>();
	JASSERT(IsValid(ProjectilePool), "Failed to get UProjectilePoolSubsystem");
	
	FVector Direction =Target->GetActorLocation() - OwnerPawn->GetActorLocation();
    Direction.Normalize();
    
    FRotator ProjectileRotator = Direction.Rotation();
    FVector ProjectilePosition = SpawnTransform.GetLocation();
	
	AActor* One = ProjectilePool->Get(ProjectileClass, ProjectilePosition, ProjectileRotator);
	JASSERT(IsValid(One), "Failed to get projectile from pool");
	
	AProjectileBase* Projectile = Cast<AProjectileBase>(One);
	JASSERT(IsValid(Projectile), "Failed to cast projectile to AProjectileBase");
	
	Projectile->SetAttackInfo(OwnerController, OwnerPawn);
	Projectile->SetActorLocationAndRotation(ProjectilePosition, ProjectileRotator);
}
