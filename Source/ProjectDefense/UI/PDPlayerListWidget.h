#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PDPlayerListWidget.generated.h"

class UHorizontalBox;
class UPDOtherPlayerStatusWidget;
class APDGameStateBase;
class APDPlayerController;

UCLASS()
class PROJECTDEFENSE_API UPDPlayerListWidget : public UUserWidget
{
    GENERATED_BODY()

protected:
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;

    // 다른 플레이어 위젯이 들어가는 컨테이너
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UHorizontalBox> HorizontalBox_PlayerList;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Player|UI")
    TSubclassOf<UPDOtherPlayerStatusWidget> OtherPlayerStatusClass;

    UPROPERTY()
    TObjectPtr<APDGameStateBase> PDGameState;

    UPROPERTY()
    TObjectPtr<APDPlayerController> PDPlayerController;

    void RefreshPlayerList();
};
