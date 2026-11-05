// Fill out your copyright notice in the Description page of Project Settings.


#include "BTTask_SetMonsterState.h"

#include "JUtility.h"
#include "Monster/AiController/PDAiController.h"
#include "Monster/Character/PDMonsterCharacter.h"

EBTNodeResult::Type UBTTask_SetMonsterState::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	Super::ExecuteTask(OwnerComp, NodeMemory);
	
	APDAiController* AiController = Cast<APDAiController>(OwnerComp.GetAIOwner());
	JASSERT_TASK(IsValid(AiController), "AIController should not be null");
		
	APDMonsterCharacter* Monster = Cast<APDMonsterCharacter>(AiController->GetPawn());
	JASSERT_TASK(IsValid(Monster), "Character should not be null");
	
	Monster->SetMonsterState(NewState);
	
	return EBTNodeResult::Succeeded;
}
