// Fill out your copyright notice in the Description page of Project Settings.


#include "BTD_CheckDistance.h"

#include "AIController.h"
#include "JUtility.h"
#include "BehaviorTree/BlackboardComponent.h"

bool UBTD_CheckDistance::CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const
{
	Super::CalculateRawConditionValue(OwnerComp, NodeMemory);
	
	UBlackboardComponent* BlackboardComp = OwnerComp.GetBlackboardComponent();
	
	UObject* TargetObject = BlackboardComp->GetValueAsObject(GetSelectedBlackboardKey());
	JASSERT_BOOL(IsValid(TargetObject), "Target object should not be null");
	
	AActor* TargetActor = Cast<AActor>(TargetObject);
	JASSERT_BOOL(IsValid(TargetActor), "Target actor should not be null");
	
	AAIController* AiController = Cast<AAIController>(OwnerComp.GetAIOwner());
	JASSERT_BOOL(IsValid(AiController), "AI Controller should not be null");
	
	AActor* AiCharacter = AiController->GetPawn();
	JASSERT_BOOL(IsValid(AiCharacter), "Owner actor should not be null");
	
	float Distance = FVector::Distance(AiCharacter->GetActorLocation(), TargetActor->GetActorLocation());

	switch (CompareOperation)
	{
	case ECompareOperation::Less:
		return Distance < DistanceThreshold;
		
	case ECompareOperation::LessOrEqual:
		return Distance <= DistanceThreshold;
		
	case ECompareOperation::Greater:
		return Distance > DistanceThreshold;
		
	case ECompareOperation::GreaterOrEqual:
		return Distance >= DistanceThreshold;
		
	default:
		JLog("Compare operation not implemented");
		return false;
	}
}
	