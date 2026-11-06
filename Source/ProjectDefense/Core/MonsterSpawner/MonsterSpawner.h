
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MonsterSpawner.generated.h"

class ATriggerBox;

UCLASS()
class PROJECTDEFENSE_API AMonsterSpawner : public AActor
{
	GENERATED_BODY()

public:
	AMonsterSpawner();

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

protected:
	UPROPERTY(EditInstanceOnly)
	TMap<FName, TObjectPtr<ATriggerBox>> SpawnAreas;
};
