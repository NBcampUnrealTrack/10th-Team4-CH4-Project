#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PDBunkerHealthWidget.generated.h"

class UProgressBar;
class UTextBlock;
class ABunker;

UCLASS()
class PROJECTDEFENSE_API UPDBunkerHealthWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    void SetBunker(ABunker* InBunker);

    void UpdateBunkerHealth(ABunker* InBunker);

protected:
    virtual void NativeDestruct() override;

    void HandleBunkerHealthChanged();

    void HideHealthWidget();

protected:
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UProgressBar> ProgressBar_BunkerHP;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> Text_BunkerHP;

    UPROPERTY()
    TObjectPtr<ABunker> Bunker;

    FTimerHandle HideTimerHandle;
};
