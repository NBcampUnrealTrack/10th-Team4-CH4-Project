// Fill out your copyright notice in the Description page of Project Settings.


#include "BTTask_PrintDistance.h"

#include "JUtility.h"
#include "BehaviorTree/BlackboardComponent.h"

EBTNodeResult::Type UBTTask_PrintDistance::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	Super::ExecuteTask(OwnerComp, NodeMemory);
	
	UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
	
	AActor* ActorA = Cast<AActor>(Blackboard->GetValueAsObject(ActorAKey.SelectedKeyName));
	AActor* ActorB = Cast<AActor>(Blackboard->GetValueAsObject(ActorBKey.SelectedKeyName));
	
	float Distance = FVector::Dist(ActorA->GetActorLocation(), ActorB->GetActorLocation());
	JLog("Distance between %s and %s is %f", *ActorA->GetName(), *ActorB->GetName(), Distance);
	return EBTNodeResult::Succeeded;
}
