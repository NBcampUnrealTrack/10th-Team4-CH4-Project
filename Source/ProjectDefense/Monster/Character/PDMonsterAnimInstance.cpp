// Fill out your copyright notice in the Description page of Project Settings.


#include "PDMonsterAnimInstance.h"

#include "JUtility.h"
#include "PDMonsterCharacter.h"

void UPDMonsterAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();
}

void UPDMonsterAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);
	
	if (!GetWorld()->IsGameWorld())
	{
		return;
	}

	AActor* OwnerActor = GetOwningActor();
	APDMonsterCharacter* Monster = Cast<APDMonsterCharacter>(OwnerActor);
	JASSERT(IsValid(Monster), "Character should not be null");
	
	MonsterState = Monster->GetMonsterState();
}