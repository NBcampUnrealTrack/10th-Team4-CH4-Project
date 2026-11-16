// Fill out your copyright notice in the Description page of Project Settings.


#include "BTTask_FindBunker.h"

#include "AIController.h"
#include "Kismet/GameplayStatics.h"
#include "JUtility.h"
#include "Actor/Bunker/Bunker.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Monster/AiController/PDAiController.h"
#include "Monster/Character/PDMonsterCharacter.h"
#include "Subsystems/ImportantObjectsCache.h"

EBTNodeResult::Type UBTTask_FindBunker::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	Super::ExecuteTask(OwnerComp, NodeMemory);
		
	UImportantObjectsCache* ImportantObjectsCache 
		= OwnerComp.GetWorld()->GetSubsystem<UImportantObjectsCache>();
	
	JASSERT_TASK(IsValid(ImportantObjectsCache)
		,"ImportantObjectsCache is null");

	ABunker* Bunker = ImportantObjectsCache->GetBunker();
	if (IsValid(Bunker))
	{
		OwnerComp.GetBlackboardComponent()->SetValueAsObject(
			APDAiController::TargetValueName
			, Bunker);
		
		APDMonsterCharacter* MonsterCharacter 
			= Cast<APDMonsterCharacter>(OwnerComp.GetAIOwner()->GetPawn());
		
		MonsterCharacter->SetAttackTarget(Bunker);
	
		return EBTNodeResult::Succeeded;
	}
	else
	{
		OwnerComp.GetBlackboardComponent()->ClearValue(
			APDAiController::TargetValueName);
		
		return EBTNodeResult::Failed;
	}
}
