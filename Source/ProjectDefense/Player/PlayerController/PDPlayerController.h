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
	virtual void SetupInputComponent() override;
	virtual void OnRep_PlayerState() override;
	virtual void OnPossess(APawn* InPawn) override;

	void NotifyPlayerStateReady();

	void ToggleShop();
	void TogglePauseMenu();

	void HandleItemClicked(FName ItemId);
	void HandleGameResultChanged();

	UFUNCTION(BlueprintCallable, Category = "Player|UI")
	void ClosePauseMenu();

	UFUNCTION(BlueprintCallable, Category = "Player|UI")
	void CopyInviteCodeToClipboard();

	UFUNCTION(Server, Reliable)
	void Server_TryPurchaseItem(FName ItemId);

protected:
	// 입력
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Player|Input")
	TObjectPtr<UInputMappingContext> InputMappingContext;

	UPROPERTY(EditDefaultsOnly, Category = "Player|Input")
	TObjectPtr<UInputAction> ToggleShopAction;

	UPROPERTY(EditDefaultsOnly, Category = "Player|Input")
	TObjectPtr<UInputAction> TogglePauseMenuAction;

	// 무기
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Player|Weapon")
	TObjectPtr<UDataTable> WeaponDataTable;

	// HUD
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Player|UI")
	TSubclassOf<UUserWidget> PlayerHUDClass;

	UPROPERTY()
	TObjectPtr<UUserWidget> PlayerHUD;

	// 상점
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Player|Shop")
	TSubclassOf<UShopPresenter> ShopPresenterClass;

	UPROPERTY()
	TObjectPtr<UShopPresenter> ShopPresenter;

	UPROPERTY(EditDefaultsOnly, Category = "Player|Shop")
	TObjectPtr<UDataTable> ShopItemDataTable;

	// ESC 화면
	UPROPERTY(EditDefaultsOnly, Category = "Player|UI")
	TSubclassOf<UUserWidget> PauseMenuWidgetClass;

	UPROPERTY()
	TObjectPtr<UUserWidget> PauseMenuWidget;

	// 결과 화면
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Player|UI")
	TSubclassOf<UUserWidget> ResultScreenWidgetClass;

	UPROPERTY()
	TObjectPtr<UUserWidget> ResultScreenWidget;
};
