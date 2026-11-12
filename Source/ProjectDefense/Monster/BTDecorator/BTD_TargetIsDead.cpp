// Fill out your copyright notice in the Description page of Project Settings.


#include "BTD_TargetIsDead.h"

#include "JUtility.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "CommonComponents/StatComponent.h"
#include "CommonComponents/StatKey.h"
#include "Interaction/AliveStateInterface.h"

bool UBTD_TargetIsDead::CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const
{
	Super::CalculateRawConditionValue(OwnerComp, NodeMemory);
	
	UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
	UObject* TargetObject = Blackboard->GetValueAsObject(TargetActorKey.SelectedKeyName);
	IAliveStateInterface* AliveInterface = Cast<IAliveStateInterface>(TargetObject);
	JASSERT_BOOL((nullptr != AliveInterface)
		, "TargetActor does not implement IAliveStateInterface");
	
	return !AliveInterface->IsAlive();
}
