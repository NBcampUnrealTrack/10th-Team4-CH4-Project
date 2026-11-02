// Fill out your copyright notice in the Description page of Project Settings.


#include "BTD_CompareMonsterState.h"

#include "AIController.h"
#include "JUtility.h"
#include "Monster/Character/PDMonsterCharacter.h"

UBTD_CompareMonsterState::UBTD_CompareMonsterState()
{	
	bNotifyTick = true;
}

void UBTD_CompareMonsterState::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);
	
	OwnerComp.RequestExecution(this);
}

bool UBTD_CompareMonsterState::CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const
{
	Super::CalculateRawConditionValue(OwnerComp, NodeMemory);
	
	AAIController* AIController = OwnerComp.GetAIOwner();
	JASSERT_BOOL(IsValid(AIController), "AIController should not be null");
	
	APDMonsterCharacter* MonsterCharacter = Cast<APDMonsterCharacter>(AIController->GetPawn());
	JASSERT_BOOL(IsValid(MonsterCharacter), "MonsterCharacter should not be null");

	EMonsterState State = MonsterCharacter->GetMonsterState();
	if (bIsEqualOrNotEqual)
	{
		return State == CompareMonsterState;	
	}
	else
	{
		return State != CompareMonsterState;
	}
}
