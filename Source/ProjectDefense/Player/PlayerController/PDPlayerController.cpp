#include "PDPlayerController.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "InputMappingContext.h"

#include "UI/ShopPresenter.h"

APDPlayerController::APDPlayerController()
{
}

void APDPlayerController::BeginPlay()
{
    Super::BeginPlay();

    if (!IsLocalController())
    {
        return;
    }

    ULocalPlayer* LocalPlayer = GetLocalPlayer();
    if (!LocalPlayer)
    {
        return;
    }

    UEnhancedInputLocalPlayerSubsystem* Subsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>();
    if (!Subsystem || !InputMappingContext)
    {
        return;
    }

    // Mapping Context 등록
    Subsystem->AddMappingContext(InputMappingContext, 0);

    ShopPresenter = NewObject<UShopPresenter>(this, ShopPresenterClass);
    if (IsValid(ShopPresenter)) {
        ShopPresenter->DoInitialize(this);
    }
    else {
        UE_LOG(LogTemp, Error, TEXT("APDPlayerController::BeginPlay // ShopPresenter is Null"));
    }
}
