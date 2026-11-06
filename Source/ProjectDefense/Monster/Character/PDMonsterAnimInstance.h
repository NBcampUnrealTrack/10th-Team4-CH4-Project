// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "PDMonsterAnimInstance.generated.h"

enum class EMonsterState : uint8;

UCLASS()
class PROJECTDEFENSE_API UPDMonsterAnimInstance : public UAnimInstance
{
	GENERATED_BODY()
	
public:
	virtual void NativeInitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;
		
	UFUNCTION()
	void AnimNotify_OnAttack();
	
protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "===Monster===")
	EMonsterState MonsterState;
};
