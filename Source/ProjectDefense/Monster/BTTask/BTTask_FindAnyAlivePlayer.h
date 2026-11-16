// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "BTTask_FindAnyAlivePlayer.generated.h"

UCLASS()
class PROJECTDEFENSE_API UBTTask_FindAnyAlivePlayer : public UBTTaskNode
{
	GENERATED_BODY()
	
public:
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	
protected:
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FBlackboardKeySelector TargetKey;
};
