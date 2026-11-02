// Fill out your copyright notice in the Description page of Project Settings.


#include "PDAiController.h"

void APDAiController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	
	RunBehaviorTree(BehaviorTreeAsset);
}
