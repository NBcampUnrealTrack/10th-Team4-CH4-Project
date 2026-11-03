
#include "PDGameInstance.h"

#include "CreateSessionCallbackProxyAdvanced.h"

#include "OnlineSubsystem.h"
#include "OnlineSubsystemUtils.h"
#include "OnlineSessionSettings.h"
#include "Interfaces/OnlineSessionInterface.h"

#include "Kismet/GameplayStatics.h"

void UPDGameInstance::HostGame()
{
	if (!CanStartSessionOperation() || InGameLevelName.IsNone())
	{
		return;
	}

	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!IsValid(PC))
	{
		return;
	}

	// 12 자리 초대 코드 생성
	const FString InviteCode = FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(12).ToUpper();

	FSessionPropertyKeyPair CodeSetting;
	CodeSetting.Key = InviteCodeKey;
	CodeSetting.Data.SetValue(InviteCode);

	// 설정 값으로 초대 코드 등록
	TArray<FSessionPropertyKeyPair> ExtraSettings;
	ExtraSettings.Add(CodeSetting);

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

void UPDGameInstance::FindGameByCode(const FString& Code)
{
	if (!CanStartSessionOperation())
	{
		return;
	}

	const FString InputCode = Code.TrimStartAndEnd().ToUpper();

	if (InputCode.Len() != 12)
	{
		return;
	}

	PendingInviteCode = InputCode;
	bSearching = true;

	OnSessionSearchRequested();
}

FString UPDGameInstance::GetInviteCode() const
{
	FString Code;

	// 온라인 기능 가져오기
	IOnlineSubsystem* OnlineSubsystem = Online::GetSubsystem(GetWorld());
	if (!OnlineSubsystem)
	{
		return Code;
	}

	// 세션 관리 기능 가져오기
	IOnlineSessionPtr Sessions = OnlineSubsystem->GetSessionInterface();
	if (!Sessions.IsValid())
	{
		return Code;
	}

	const FNamedOnlineSession* Session = Sessions->GetNamedSession(NAME_GameSession);

	if (Session)
	{
		Session->SessionSettings.Get(InviteCodeKey, Code);
	}

	return Code;
}

bool UPDGameInstance::CanStartSessionOperation() const
{
	// 방을 이미 생성 중이거나 탐색 중이면 flase
	if (CreateProxy || bSearching)
	{
		return false;
	}

	IOnlineSubsystem* OnlineSubsystem = Online::GetSubsystem(GetWorld());
	if (!OnlineSubsystem)
	{
		return false;
	}

	IOnlineSessionPtr Sessions = OnlineSubsystem->GetSessionInterface();
	if (!Sessions.IsValid())
	{
		return false;
	}

	// 현재 관리 중인 게임 세션이 없으면 true, 있으면 false
	return Sessions->GetNamedSession(NAME_GameSession) == nullptr;
}

void UPDGameInstance::OnCreateSuccess()
{
	CreateProxy = nullptr;

	UE_LOG(LogTemp, Log, TEXT("방 생성 성공. 초대 코드: %s"), *GetInviteCode());

	UGameplayStatics::OpenLevel(this, InGameLevelName, true, TEXT("listen"));
}

void UPDGameInstance::OnCreateFailure()
{
	CreateProxy = nullptr;

	UE_LOG(LogTemp, Warning, TEXT("세션 생성 실패"));
}

void UPDGameInstance::OnFindSuccess(const TArray<FBlueprintSessionResult>& Results)
{
	if (!bSearching)
	{
		return;
	}

	bSearching = false;

	// 방의 정보가 들어있는 객체 -> 그 중에서 초대 코드와 일치하는 방을 저장
	FBlueprintSessionResult FoundSession;
	int32 MatchCount = 0;

	for (const FBlueprintSessionResult& Result : Results)
	{
		if (!Result.OnlineResult.IsValid())
		{
			continue;
		}

		FString Code;

		// 초대 코드와 일치한 방만 카운트
		if (Result.OnlineResult.Session.SessionSettings.Get(InviteCodeKey, Code) && Code == PendingInviteCode)
		{
			FoundSession = Result;
			++MatchCount;
		}
	}

	PendingInviteCode.Empty();

	if (MatchCount == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("해당 코드의 방을 찾지 못했습니다."));
		return;
	}

	if (MatchCount > 1)
	{
		UE_LOG(LogTemp, Warning, TEXT("초대 코드와 같은 방이 여러개 있습니다."));
		return;
	}

	OnCodeSessionFound(FoundSession);
}

void UPDGameInstance::OnFindFailure()
{
	bSearching = false;
	PendingInviteCode.Empty();

	UE_LOG(LogTemp, Warning, TEXT("방 검색 실패"));
}
