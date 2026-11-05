#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "PDPlayerController.generated.h"

class UInputMappingContext;
class UShopPresenter;
class UUserWidget;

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

	// HUD
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Player|UI")
	TSubclassOf<UUserWidget> PlayerHUDClass;

	UPROPERTY()
	TObjectPtr<UUserWidget> PlayerHUD;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Player|Shop")
	TSubclassOf<UShopPresenter> ShopPresenterClass;

	UPROPERTY()
	TObjectPtr<UShopPresenter> ShopPresenter;

};
