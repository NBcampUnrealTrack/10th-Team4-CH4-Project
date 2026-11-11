// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/Decorators/BTDecorator_Blackboard.h"
#include "BTD_ActorMoved.generated.h"

/**
 * 
 */
UCLASS()
class PROJECTDEFENSE_API UBTD_ActorMoved : public UBTDecorator
{
	GENERATED_BODY()
public:
	UBTD_ActorMoved();
	
protected:
	virtual bool CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const override;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "===ActorMoved===")
	float Threshold;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "===ActorMoved===")
	FBlackboardKeySelector SavedLocationKey;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "===ActorMoved===")
	FBlackboardKeySelector ObservedActorKey;;
};
