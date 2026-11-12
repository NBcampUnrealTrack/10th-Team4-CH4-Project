// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTDecorator.h"
#include "BTD_TargetIsDead.generated.h"

/**
 * 
 */
UCLASS()
class PROJECTDEFENSE_API UBTD_TargetIsDead : public UBTDecorator
{
	GENERATED_BODY()
	
public:
	virtual bool CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const override;
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "===TargetIsDead===")
	FBlackboardKeySelector TargetActorKey;
};
