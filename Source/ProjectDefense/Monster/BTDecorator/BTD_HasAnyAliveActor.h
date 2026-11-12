// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTDecorator.h"
#include "BTD_HasAnyAliveActor.generated.h"

/**
 * 
 */
UCLASS()
class PROJECTDEFENSE_API UBTD_HasAnyAliveActor : public UBTDecorator
{
	GENERATED_BODY()
public:
	virtual bool CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const override;
	
protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "===HasAnyAliveActor===")
	TArray<TSubclassOf<AActor>> SearchingClasses;
};
