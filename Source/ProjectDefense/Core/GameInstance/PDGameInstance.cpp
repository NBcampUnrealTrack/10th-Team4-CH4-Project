
#include "PDGameInstance.h"

#include "CreateSessionCallbackProxyAdvanced.h"
#include "Kismet/GameplayStatics.h"

void UPDGameInstance::Init()
{

}

void UPDGameInstance::HostGame()
{
	if (CreateProxy || InGameLevelName.IsNone())
	{
		return;
	}

	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!IsValid(PC))
	{
		return;
	}

	TArray<FSessionPropertyKeyPair> ExtraSettings;

	// 세션 생성을 Staem에게 요청하기 위해서 필요한 설정을 담은 CreateProxy 객체 생성
	CreateProxy = UCreateSessionCallbackProxyAdvanced::CreateAdvancedSession(this, ExtraSettings, PC, 4);
	if (!CreateProxy)
	{
		return;
	}

	// 세션 생성 성공/실패 결과가 도착할 때 실행될 함수 바인딩
	CreateProxy->OnSuccess.AddDynamic(this, &UPDGameInstance::OnCreateSuccess);
	CreateProxy->OnFailure.AddDynamic(this, &UPDGameInstance::OnCreateFailure);

	// 실제로 Steam에 세션 생성 요청 시작
	CreateProxy->Activate();
}

void UPDGameInstance::OnCreateSuccess()
{
	CreateProxy = nullptr;

	UGameplayStatics::OpenLevel(this, InGameLevelName, true, TEXT("listen"));
}

void UPDGameInstance::OnCreateFailure()
{
	CreateProxy = nullptr;

	UE_LOG(LogTemp, Warning, TEXT("세션 생성 실패"));
}
