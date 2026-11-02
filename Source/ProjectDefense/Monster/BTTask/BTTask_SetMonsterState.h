// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "BTTask_SetMonsterState.generated.h"

enum class EMonsterState : uint8;
/**
 * 
 */
UCLASS()
class PROJECTDEFENSE_API UBTTask_SetMonsterState : public UBTTaskNode
{
	GENERATED_BODY()
	
public:	
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	
protected:
	UPROPERTY(EditAnywhere, Category = "Monster")
	EMonsterState NewState;	
};
