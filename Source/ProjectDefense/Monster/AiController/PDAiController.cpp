// Fill out your copyright notice in the Description page of Project Settings.


#include "PDAiController.h"

#include "BehaviorTree/BlackboardComponent.h"
#include "Perception/AIPerceptionComponent.h"

APDAiController::APDAiController()
{
	Perception = CreateDefaultSubobject<UAIPerceptionComponent>(TEXT("Perception"));
	Perception->OnTargetPerceptionInfoUpdated.AddDynamic(this, &APDAiController::OnTargetPerceptionInfoUpdated);
	Perception->OnTargetPerceptionUpdated.AddDynamic(this, &APDAiController::OnTargetPerceptionUpdated);
}

void APDAiController::OnTargetPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus)
{
	if (Stimulus.WasSuccessfullySensed())
	{
		return;
	}
	UObject* Target = Blackboard->GetValueAsObject(TargetValueName);
	if (!IsValid(Target))
	{
		Blackboard->SetValueAsObject(TargetValueName, Target);
	}
}

void APDAiController::OnTargetPerceptionInfoUpdated(const FActorPerceptionUpdateInfo& UpdateInfo)
{
}

void APDAiController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	
	RunBehaviorTree(BehaviorTreeAsset);
}
