// Fill out your copyright notice in the Description page of Project Settings.


#include "BTD_ActorMoved.h"

#include "JUtility.h"
#include "BehaviorTree/BlackboardComponent.h"

UBTD_ActorMoved::UBTD_ActorMoved()
{
	Threshold = 1.0f;
}

bool UBTD_ActorMoved::CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const
{
	Super::CalculateRawConditionValue(OwnerComp, NodeMemory);
	
	UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
	FVector SavedLocation = Blackboard->GetValueAsVector(SavedLocationKey.SelectedKeyName);
	
	AActor* ObservedActor = Cast<AActor>(Blackboard->GetValueAsObject(ObservedActorKey.SelectedKeyName));
	JASSERT_BOOL(IsValid(ObservedActor), "ObservedActor is null");
	
	FVector CurrentLocation = ObservedActor->GetActorLocation();
	
	float DistanceSqr = FVector::DistSquared(SavedLocation, CurrentLocation);
	return DistanceSqr >= Threshold * Threshold;
}
