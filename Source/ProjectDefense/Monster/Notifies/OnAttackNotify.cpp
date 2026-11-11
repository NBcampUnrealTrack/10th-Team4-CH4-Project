// Fill out your copyright notice in the Description page of Project Settings.


#include "OnAttackNotify.h"

#include "JUtility.h"
#include "CommonComponents/StatComponent.h"
#include "CommonComponents/StatKey.h"
#include "Engine/OverlapResult.h"
#include "Kismet/GameplayStatics.h"
#include "Monster/AttackCollision.h"

UOnAttackNotify::UOnAttackNotify()
{
	bShouldDrawDebugSphere = true;
}

void UOnAttackNotify::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);

	FTransform SocketTransform
		= MeshComp->GetSocketTransform(CollisionSpawningSocketName
			, ERelativeTransformSpace::RTS_World);

	if (bShouldDrawDebugSphere)
	{
		DrawDebugSphere(
			MeshComp->GetWorld()
			, SocketTransform.GetLocation()
			, Radius
			, 12
			, FColor::Red
			, false
			, 1.0f
			, 0
			, 1.0f);
	}

	if (!IsValid(MeshComp->GetOwner()))
	{
		return;
	}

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

	APawn* Owner = Cast<APawn>(MeshComp->GetOwner());
	UStatComponent* StatComponent = Owner->FindComponentByClass<UStatComponent>();

	if (!IsValid(Owner->GetController()))
	{
		JError("Owner's controller is not valid, something was wrong");
		return;
	}

	FCollisionObjectQueryParams ObjectTypes;
	ObjectTypes.AddObjectTypesToQuery(ECC_Pawn);
	ObjectTypes.AddObjectTypesToQuery(ECC_WorldDynamic);

	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(Owner->GetController());
	TArray<FOverlapResult> OverlapResults;

	if (MeshComp->GetWorld()->OverlapMultiByObjectType(
		OverlapResults
		, SocketTransform.GetLocation()
		, FQuat::Identity
		, ObjectTypes
		, FCollisionShape::MakeSphere(Radius)))
	{
		TSet<AActor*> UniqueActors;
		UniqueActors.Reserve(OverlapResults.Num());

		for (const FOverlapResult& Result : OverlapResults)
		{
			if (!IsValid(Result.GetActor()))
			{
				continue;
			}
			
			for (FName ActorName : OverlappedTagNames)
			{
				if (Result.GetActor()->ActorHasTag(ActorName))
				{
					UniqueActors.Add(Result.GetActor());
					break;
				}
			}
		}

		for (AActor* Actor : UniqueActors)
		{
			float Damage = StatComponent->GetFloatStatValue(EStatKey::Attack);

			UGameplayStatics::ApplyDamage(
				Actor
				, Damage
				, Owner->GetController()
				, Owner
				, UDamageType::StaticClass());

			break;
		}
	}
}
