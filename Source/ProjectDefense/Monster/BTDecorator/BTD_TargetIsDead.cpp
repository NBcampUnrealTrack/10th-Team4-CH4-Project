// Fill out your copyright notice in the Description page of Project Settings.


#include "BTD_TargetIsDead.h"

#include "JUtility.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "CommonComponents/StatComponent.h"
#include "CommonComponents/StatKey.h"

bool UBTD_TargetIsDead::CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const
{
	Super::CalculateRawConditionValue(OwnerComp, NodeMemory);
	
	UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
	UObject* TargetObject = Blackboard->GetValueAsObject(TargetActorKey.SelectedKeyName);
	AActor* TargetActor = Cast<AActor>(TargetObject);
	JASSERT_BOOL(IsValid(TargetActor), "TargetActor is not valid");
	
	UStatComponent* StatComponent = TargetActor->GetComponentByClass<UStatComponent>();
	JASSERT_BOOL(IsValid(StatComponent), "TargetActor's StatComponent is not valid");
	
	float Health = StatComponent->GetFloatStatValue(EStatKey::Hp);
	
	return Health <= 0.0f;
}