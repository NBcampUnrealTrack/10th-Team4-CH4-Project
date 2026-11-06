// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "OnAttackNotify.generated.h"

class AAttackCollision;
/**
 * 
 */
UCLASS()
class PROJECTDEFENSE_API UOnAttackNotify : public UAnimNotify
{
	GENERATED_BODY()
	
public:
	virtual void Notify(USkeletalMeshComponent* MeshComp
		, UAnimSequenceBase* Animation
		, const FAnimNotifyEventReference& EventReference) override;
	
protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "===Attack===")
	TSubclassOf<AAttackCollision> AttackCollisionClass;	
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "===Attack===")
	FName CollisionSpawningSocketName;
};
