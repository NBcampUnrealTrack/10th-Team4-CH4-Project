// Fill out your copyright notice in the Description page of Project Settings.


#include "BTTask_StopTree.h"

EBTNodeResult::Type UBTTask_StopTree::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	Super::ExecuteTask(OwnerComp, NodeMemory);
	
	OwnerComp.StopTree(EBTStopMode::Safe);
	
	return EBTNodeResult::Succeeded;
}
