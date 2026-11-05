// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "PDMonsterAnimInstance.generated.h"

enum class EMonsterState : uint8;
/**
 * 
 */
UCLASS()
class PROJECTDEFENSE_API UPDMonsterAnimInstance : public UAnimInstance
{
	GENERATED_BODY()
	
public:
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;
	
protected:
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	EMonsterState MonsterState;
};
