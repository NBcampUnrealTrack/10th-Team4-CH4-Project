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
	
	AController* Controller = MeshComp->GetAttachParentActor()->GetInstigatorController();
	APawn* Owner = Controller->GetPawn();
	UStatComponent* StatComponent = Owner->FindComponentByClass<UStatComponent>();
	JASSERT(IsValid(Controller), "Controller should not be null");
	
	AAttackCollision* AttackCollision
		= MeshComp->GetWorld()->SpawnActorDeferred<AAttackCollision>(
			AttackCollisionClass
			, SocketTransform
			, Controller
			, Owner);	
	
	JASSERT(IsValid(AttackCollision), "AttackCollision should not be null, something was wrong");
	
	float Damage = StatComponent->GetFloatStatValue(EStatKey::Attack);
	AttackCollision->SetDamage(Damage);
	
	AttackCollision->FinishSpawning(SocketTransform);
}
