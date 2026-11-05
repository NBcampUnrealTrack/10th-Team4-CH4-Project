// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTDecorator.h"
#include "BTD_CompareMonsterState.generated.h"

enum class EMonsterState : uint8;
/**
 * 
 */
UCLASS()
class PROJECTDEFENSE_API UBTD_CompareMonsterState : public UBTDecorator
{
	GENERATED_BODY()
public:
	UBTD_CompareMonsterState();
	
	virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
	virtual bool CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const override;
protected:
	//True: Equal, False: Not Equal
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Blackboard")
	bool bIsEqualOrNotEqual;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Blackboard")
	EMonsterState CompareMonsterState;
};
