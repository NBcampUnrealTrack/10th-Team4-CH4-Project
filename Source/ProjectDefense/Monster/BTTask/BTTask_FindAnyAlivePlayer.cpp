// Fill out your copyright notice in the Description page of Project Settings.


#include "BTTask_FindAnyAlivePlayer.h"

#include "JUtility.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Monster/AiController/PDAiController.h"
#include "Monster/Character/PDMonsterCharacter.h"
#include "Player/Character/PDPlayerCharacter.h"
#include "Subsystems/ImportantObjectsCache.h"

EBTNodeResult::Type UBTTask_FindAnyAlivePlayer::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	Super::ExecuteTask(OwnerComp, NodeMemory);
	
	UImportantObjectsCache* ImportantObjectsCache 
		= OwnerComp.GetWorld()->GetSubsystem<UImportantObjectsCache>();
	
	JASSERT_TASK(IsValid(ImportantObjectsCache)
		,"ImportantObjectsCache is null");

	TArray<TObjectPtr<APDPlayerCharacter>> SpawnedPlayerCharacters 
	= ImportantObjectsCache->GetSpawnedPlayerCharacters();
	
	TArray<TObjectPtr<APDPlayerCharacter>> AlivePlayerCharacters;
	for (TObjectPtr<APDPlayerCharacter> PlayerCharacter : SpawnedPlayerCharacters)
	{
		if ( PlayerCharacter->IsAlive() )
		{
			AlivePlayerCharacters.Add(PlayerCharacter);
		}
	}
	
	//find closest players which alive
	
	TObjectPtr<APDPlayerCharacter> ClosestAlivePlayer = nullptr;
	float MinDistance = TNumericLimits<float>::Max();
	FVector MyLocation = OwnerComp.GetOwner()->GetActorLocation();
	for (TObjectPtr<APDPlayerCharacter> PlayerCharacter : AlivePlayerCharacters)
	{
		float Distance = FVector::Dist(MyLocation, PlayerCharacter->GetActorLocation());
		if (Distance < MinDistance)
		{
			MinDistance = Distance;
			ClosestAlivePlayer = PlayerCharacter;
		}
	}
	
	if (ClosestAlivePlayer)
	{
		OwnerComp.GetBlackboardComponent()->SetValueAsObject(
			APDAiController::TargetValueName
			, ClosestAlivePlayer);
		
		APDMonsterCharacter* MonsterCharacter 
			= Cast<APDMonsterCharacter>(OwnerComp.GetAIOwner()->GetPawn());
		
		MonsterCharacter->SetAttackTarget(ClosestAlivePlayer);
	
		return EBTNodeResult::Succeeded;
	}
	else
	{
		OwnerComp.GetBlackboardComponent()->ClearValue(
			APDAiController::TargetValueName);
		
		return EBTNodeResult::Failed;
	}
}
