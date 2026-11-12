// Fill out your copyright notice in the Description page of Project Settings.


#include "BTTask_SetVectorFromActor.h"

#include "JUtility.h"
#include "BehaviorTree/BlackboardComponent.h"

UBTTask_SetVectorFromActor::UBTTask_SetVectorFromActor()
{
	SourceActorKey.AddObjectFilter(this
		, GET_MEMBER_NAME_CHECKED(UBTTask_SetVectorFromActor, SourceActorKey)
		, AActor::StaticClass());
}

EBTNodeResult::Type UBTTask_SetVectorFromActor::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	Super::ExecuteTask(OwnerComp, NodeMemory);

	UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
	AActor* SourceActor = Cast<AActor>(Blackboard->GetValueAsObject(SourceActorKey.SelectedKeyName));
	if (!IsValid(SourceActor))
	{
		JError("SourceActor is null");
		return EBTNodeResult::Failed;
	}
	
	Blackboard->SetValueAsVector(LocationKey.SelectedKeyName, SourceActor->GetActorLocation());
	
	return EBTNodeResult::Succeeded;
}
