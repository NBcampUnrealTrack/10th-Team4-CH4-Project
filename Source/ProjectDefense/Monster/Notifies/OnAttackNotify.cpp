// Fill out your copyright notice in the Description page of Project Settings.


#include "OnAttackNotify.h"

#include "JUtility.h"
#include "CommonComponents/StatComponent.h"
#include "CommonComponents/StatKey.h"
#include "Monster/AttackCollision.h"

void UOnAttackNotify::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
                             const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);
	
	if (!MeshComp->GetOwner()->HasAuthority())
	{
		return;
	}
	
	if (!IsValid(MeshComp->GetWorld()))
	{
		return;
	}
	
	if (!MeshComp->GetWorld()->IsGameWorld())
	{
		return;
	}
	
	JASSERT(IsValid(AttackCollisionClass), "MeshComp should not be null");
	
	FTransform SocketTransform 
		= MeshComp->GetSocketTransform(CollisionSpawningSocketName
			, ERelativeTransformSpace::RTS_World);
	
	APawn* Owner = Cast<APawn>(MeshComp->GetOwner());
	UStatComponent* StatComponent = Owner->FindComponentByClass<UStatComponent>();
	
	if (!IsValid(Owner->GetController()))
	{
		JError("Owner's controller is not valid, something was wrong");
		return;
	}
	
	AAttackCollision* AttackCollision
		= MeshComp->GetWorld()->SpawnActorDeferred<AAttackCollision>(
			AttackCollisionClass
			, SocketTransform
			, Owner->Controller
			, Owner);	
	
	JASSERT(IsValid(AttackCollision), "AttackCollision should not be null, something was wrong");
	
	float Damage = StatComponent->GetFloatStatValue(EStatKey::Attack);
	AttackCollision->SetDamage(Damage);
	
	AttackCollision->FinishSpawning(SocketTransform);
}
