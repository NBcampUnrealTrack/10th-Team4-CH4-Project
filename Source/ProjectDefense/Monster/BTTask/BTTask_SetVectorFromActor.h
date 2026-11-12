// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/Tasks/BTTask_BlackboardBase.h"
#include "BTTask_SetVectorFromActor.generated.h"

/**
 * 
 */
UCLASS()
class PROJECTDEFENSE_API UBTTask_SetVectorFromActor : public UBTTaskNode
{
	GENERATED_BODY()
	
public:
	UBTTask_SetVectorFromActor();
	
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FBlackboardKeySelector SourceActorKey;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FBlackboardKeySelector LocationKey;
};
