#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "PDPlayerController.generated.h"

class UInputMappingContext;
class UShopPresenter;

UCLASS()
class PROJECTDEFENSE_API APDPlayerController : public APlayerController
{
	GENERATED_BODY()
	
public:
	APDPlayerController();

protected:
	virtual void BeginPlay() override;

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Player|Input")
	TObjectPtr<UInputMappingContext> InputMappingContext;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Player|Shop")
	TSubclassOf<UShopPresenter> ShopPresenterClass;

	UPROPERTY()
	TObjectPtr<UShopPresenter> ShopPresenter;

};
