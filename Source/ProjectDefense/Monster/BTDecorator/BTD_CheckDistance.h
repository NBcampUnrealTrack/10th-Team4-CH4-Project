// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/Decorators/BTDecorator_BlackboardBase.h"
#include "BTD_CheckDistance.generated.h"

UENUM(BlueprintType)
enum class ECompareOperation : uint8
{
	Equal UMETA(DisplayName = "Equal"),	
	NotEqual UMETA(DisplayName = "Not Equal"),
	Less UMETA(DisplayName = "Less"),
	LessOrEqual UMETA(DisplayName = "Less Or Equal"),
	Greater UMETA(DisplayName = "Greater"),
	GreaterOrEqual UMETA(DisplayName = "Greater Or Equal")
};

UCLASS()
class PROJECTDEFENSE_API UBTD_CheckDistance : public UBTDecorator_BlackboardBase
{
	GENERATED_BODY()
	
public:
	virtual bool CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const override;
	
protected:
	UPROPERTY(EditAnywhere, Blueprintable, Category = "Blackboard")
	ECompareOperation CompareOperation;
	
	UPROPERTY(EditAnywhere, Blueprintable, Category = "Blackboard")
	float DistanceThreshold;
};
