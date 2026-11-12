// Fill out your copyright notice in the Description page of Project Settings.


#include "BTD_HasAnyAliveActor.h"

#include "InterchangeTranslatorBase.h"
#include "Interaction/AliveStateInterface.h"
#include "Kismet/GameplayStatics.h"

bool UBTD_HasAnyAliveActor::CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const
{
	Super::CalculateRawConditionValue(OwnerComp, NodeMemory);
	
	for (TSubclassOf<AActor> Actor : SearchingClasses)
	{
		TArray<AActor*> FoundActors;
		UGameplayStatics::GetAllActorsOfClass(GetWorld(), Actor, FoundActors);
		
		for (AActor* FoundActor : FoundActors)
		{
			IAliveStateInterface* AliveInterface 
				= Cast<IAliveStateInterface>(FoundActor);
			if (AliveInterface && AliveInterface->IsAlive())
			{
				return true;
			}
		}
	}
	
	return false;
}
