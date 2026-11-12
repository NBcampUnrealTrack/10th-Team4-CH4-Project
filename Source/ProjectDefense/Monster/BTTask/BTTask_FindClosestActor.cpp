// Fill out your copyright notice in the Description page of Project Settings.


#include "BTTask_FindClosestActor.h"

#include "AIController.h"
#include "Kismet/GameplayStatics.h"
#include "JUtility.h"
#include "BehaviorTree/BlackboardComponent.h"

EBTNodeResult::Type UBTTask_FindClosestActor::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	Super::ExecuteTask(OwnerComp, NodeMemory);
	
	JASSERT_TASK(IsValid(TargetActorClass), "TargetActorClass is not valid");
	
	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), TargetActorClass, FoundActors);
	
	JASSERT_TASK(0 < FoundActors.Num()
		, "No actors found of class %s"
		, *TargetActorClass->GetName());
	
	float MinDistance = FLT_MAX;
	AActor* OwnerActor = OwnerComp.GetAIOwner()->GetPawn();
	AActor* ClosestActor = nullptr;
	for (AActor* Actor : FoundActors)
	{
		float Distance = FVector::Dist(Actor->GetActorLocation(),OwnerActor->GetActorLocation());
		if (Distance < MinDistance)
		{
			MinDistance = Distance;
			ClosestActor = Actor;
		}
	}
	
	OwnerComp.GetBlackboardComponent()->SetValueAsObject(BlackboardKey.SelectedKeyName, ClosestActor);
	return EBTNodeResult::Succeeded;
}
