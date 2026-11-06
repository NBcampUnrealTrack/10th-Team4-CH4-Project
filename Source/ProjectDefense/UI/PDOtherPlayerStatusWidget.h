#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PDOtherPlayerStatusWidget.generated.h"

class UTextBlock;
class UPDPlayerPortraitWidget;
class APDPlayerState;

UCLASS()
class PROJECTDEFENSE_API UPDOtherPlayerStatusWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    void SetPlayerState(APDPlayerState* InPlayerState);

protected:
    virtual void NativeDestruct() override;

    void UpdatePlayerName();

protected:
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UPDPlayerPortraitWidget> PlayerPortrait;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> Text_PlayerName;

    UPROPERTY()
    TObjectPtr<APDPlayerState> PDPlayerState;
};
