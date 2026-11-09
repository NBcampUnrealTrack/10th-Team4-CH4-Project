#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "PDPlayerController.generated.h"

DECLARE_MULTICAST_DELEGATE(FOnPlayerStateReady);

class UInputMappingContext;
class UShopPresenter;
class UUserWidget;
class UInputAction;
class UDataTable;

UCLASS()
class PROJECTDEFENSE_API APDPlayerController : public APlayerController
{
	GENERATED_BODY()
	
public:
	APDPlayerController();

	FOnPlayerStateReady OnPlayerStateReady;

	bool IsPauseMenuOpen() const;

protected:
	virtual void BeginPlay() override;
	virtual void OnRep_PlayerState() override;

	void NotifyPlayerStateReady();

	void ToggleShop();

	void TogglePauseMenu();

	UFUNCTION(BlueprintCallable, Category = "Player|UI")
	void ClosePauseMenu();

	UFUNCTION(BlueprintCallable, Category = "Player|UI")
	void CopyInviteCodeToClipboard();

	void HandleItemClicked(FName ItemId);

	UFUNCTION(Server, Reliable)
	void Server_TryPurchaseItem(FName ItemId);

	virtual void OnPossess(APawn* InPawn) override;

	void HandleGameResultChanged();

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Player|Input")
	TObjectPtr<UInputMappingContext> InputMappingContext;

	UPROPERTY(EditDefaultsOnly, Category = "Player|Input")
	TObjectPtr<UInputAction> ToggleShopAction;

	UPROPERTY(EditDefaultsOnly, Category = "Player|Input")
	TObjectPtr<UInputAction> TogglePauseMenuAction;

	// HUD
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Player|UI")
	TSubclassOf<UUserWidget> PlayerHUDClass;

	UPROPERTY()
	TObjectPtr<UUserWidget> PlayerHUD;

	// Shop
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Player|Shop")
	TSubclassOf<UShopPresenter> ShopPresenterClass;

	UPROPERTY()
	TObjectPtr<UShopPresenter> ShopPresenter;

	UPROPERTY(EditDefaultsOnly, Category = "Player|Shop")
	TObjectPtr<UDataTable> ShopItemDataTable;

	// Pause Menu
	UPROPERTY(EditDefaultsOnly, Category = "Player|UI")
	TSubclassOf<UUserWidget> PauseMenuWidgetClass;

	UPROPERTY()
	TObjectPtr<UUserWidget> PauseMenuWidget;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Player|UI")
	TSubclassOf<UUserWidget> ResultScreenWidgetClass;

	UPROPERTY()
	TObjectPtr<UUserWidget> ResultScreenWidget;
};
