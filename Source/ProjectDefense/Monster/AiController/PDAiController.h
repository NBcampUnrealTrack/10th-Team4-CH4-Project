// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "Perception/AIPerceptionComponent.h"
#include "PDAiController.generated.h"

UCLASS()
class PROJECTDEFENSE_API APDAiController : public AAIController
{
	GENERATED_BODY()
	
public:
	inline static const FName TargetValueName = TEXT("AttackTarget");
	inline static const FName AttackRangeValueName = TEXT("AttackRange");
public:
	APDAiController();
	
	UFUNCTION()
	void OnTargetPerceptionForgotten(AActor* Actor);
	
	UFUNCTION()
	void OnTargetPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus);
	
	virtual void OnPossess(APawn* InPawn) override;
protected:
	//Components
	UPROPERTY(EditAnywhere, Blueprintable, Category = "=== AI Controller ===")
	TObjectPtr<UAIPerceptionComponent> Perception;;
	
	UPROPERTY(EditAnywhere, Category = "AI")
	TObjectPtr<UBehaviorTree> BehaviorTreeAsset;
};
