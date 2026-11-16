// Fill out your copyright notice in the Description page of Project Settings.


#include "PDAiController.h"

#include "JUtility.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Monster/MonsterData.h"
#include "Monster/Character/PDMonsterCharacter.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISense_Damage.h"

APDAiController::APDAiController()
{
	Perception = CreateDefaultSubobject<UAIPerceptionComponent>(TEXT("Perception"));
	Perception->OnTargetPerceptionUpdated.AddDynamic(this, &APDAiController::OnTargetPerceptionUpdated);
	Perception->OnTargetPerceptionForgotten.AddDynamic(this, &APDAiController::OnTargetPerceptionForgotten);
}

void APDAiController::OnTargetPerceptionForgotten(AActor* Actor)
{
	UObject* Target = Blackboard->GetValueAsObject(TargetValueName);
	if (IsValid(Target))
	{
		Blackboard->ClearValue(TargetValueName);
	}
}

void APDAiController::OnTargetPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus)
{
	if (!Stimulus.WasSuccessfullySensed())
	{
		return;
	}
	
	if (Stimulus.Type == UAISense::GetSenseID<UAISense_Damage>())
	{
		JLog("Attacked by %s", *Actor->GetName());
		
		AController* Controller = Cast<AController>(Actor);

		FBlackboard::FKey TargetValueKeyId = Blackboard->GetKeyID(TargetValueName);
		
		if (!Blackboard->IsValidKey(TargetValueKeyId))
		{
			JError("Blackboard key %s is not valid", *TargetValueName.ToString());
			return;
		}
		
		Blackboard->SetValueAsObject(TargetValueName, Controller->GetPawn());
	}
}

void APDAiController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	
	RunBehaviorTree(BehaviorTreeAsset);
	
	APDMonsterCharacter* PossesedMonster = Cast<APDMonsterCharacter>(InPawn);
	JASSERT(IsValid(PossesedMonster), "PossedMonster cannot be null");

	const FDataTableRowHandle& TableHandle
		= PossesedMonster->GetMonsterDataTableRowHandle();
	
	const FMonsterData* Data
		= TableHandle.GetRow<FMonsterData>("On Possessed Monster Character");
	
	Blackboard = GetBlackboardComponent();
	Blackboard->SetValueAsFloat(AttackRangeValueName, Data->AttackRange);
}
