#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "PDPlayerController.generated.h"

DECLARE_MULTICAST_DELEGATE(FOnPlayerStateReady);

class UInputMappingContext;
class UShopPresenter;
class UCameraShakeBase;
class UUserWidget;
class UInputAction;
class UDataTable;
struct FShopItemData;

UCLASS()
class PROJECTDEFENSE_API APDPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	APDPlayerController();

	FOnPlayerStateReady OnPlayerStateReady;

	bool IsShopOpen() const;
	bool IsPauseMenuOpen() const;

	UFUNCTION(Server, Reliable, BlueprintCallable)
	void ServerRPCUseMortar();

	UFUNCTION(Client, Unreliable)
	void ClientRPCPlayDamaged();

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

	// 무기 상품 검증
	bool ValidateWeaponItem(const FShopItemData& ItemData) const;

	// 상품 구매 처리
	bool PurchaseWeapon(const FShopItemData& ItemData);
	bool PurchaseConsumeItem(const FShopItemData& ItemData);
	bool PurchaseBulletItem(const FShopItemData& ItemData);
	bool PurchaseStatItem(const FShopItemData& ItemData);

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

	UPROPERTY(BlueprintReadOnly)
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

protected:
	UPROPERTY(EditDefaultsOnly, Category = "Player|Damaged")
	TSubclassOf<UCameraShakeBase> DamageCameraShakeClass;

	UPROPERTY(EditDefaultsOnly, Category = "Player|Damaged", meta = (ClampMin = "0.0"))
	float DamageCameraShakeScale = 1.0f;

	UFUNCTION(BlueprintImplementableEvent, Category = "Player|Damaged")
	void PlayDamageScreenEffect();
};
