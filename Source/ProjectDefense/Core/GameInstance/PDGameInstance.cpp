
#include "PDGameInstance.h"

#include "CreateSessionCallbackProxyAdvanced.h"

#include "OnlineSubsystem.h"
#include "OnlineSubsystemUtils.h"
#include "OnlineSessionSettings.h"
#include "Online/OnlineSessionNames.h"

#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

void UPDGameInstance::Init()
{
	Super::Init();

	// 온라인 기능 가져오기
	IOnlineSubsystem* OnlineSubsystem = Online::GetSubsystem(GetWorld());
	if (!OnlineSubsystem)
	{
		return;
	}

	// 세션 관리 기능 가져오기
	Sessions = OnlineSubsystem->GetSessionInterface();
	if (!Sessions.IsValid())
	{
		return;
	}

	// 검색이 끝나면 OnFindComplete 실행
	FindCompleteHandle = Sessions->AddOnFindSessionsCompleteDelegate_Handle(FOnFindSessionsCompleteDelegate::CreateUObject(this, &UPDGameInstance::OnFindComplete));

	// 참가 처리가 끝나면 OnJoinComplete 실행
	JoinCompleteHandle = Sessions->AddOnJoinSessionCompleteDelegate_Handle(FOnJoinSessionCompleteDelegate::CreateUObject(this, &UPDGameInstance::OnJoinComplete));

	// Steam 초대를 수락하면 OnInviteAccepted 실행
	InviteAcceptedHandle = Sessions->AddOnSessionUserInviteAcceptedDelegate_Handle(FOnSessionUserInviteAcceptedDelegate::CreateUObject(this, &UPDGameInstance::OnInviteAccepted));
}

void UPDGameInstance::Shutdown()
{
	// 델리게이트 해제
	if (Sessions.IsValid())
	{
		if (FindCompleteHandle.IsValid())
		{
			Sessions->ClearOnFindSessionsCompleteDelegate_Handle(FindCompleteHandle);
		}

		if (JoinCompleteHandle.IsValid())
		{
			Sessions->ClearOnJoinSessionCompleteDelegate_Handle(JoinCompleteHandle);
		}

		if (InviteAcceptedHandle.IsValid())
		{
			Sessions->ClearOnSessionUserInviteAcceptedDelegate_Handle(InviteAcceptedHandle);
		}
	}

	Super::Shutdown();
}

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

	// 검색 조건과 결과를 담는 객체
	SessionSearch = MakeShared<FOnlineSessionSearch>();
	SessionSearch->MaxSearchResults = 100;
	SessionSearch->bIsLanQuery = false;
	SessionSearch->QuerySettings.Set(SEARCH_LOBBIES, true, EOnlineComparisonOp::Equals);

	bSearching = true;

	// 실제 검색 요청
	const bool bRequsetStarted = Sessions->FindSessions(0, SessionSearch.ToSharedRef());

	// 요청 실패
	if (!bRequsetStarted)
	{
		OnFindComplete(false);
	}
}

void UPDGameInstance::LeaveGame()
{
	if (bLeaving)
	{
		return;
	}

	if (MainMenuLevelName.IsNone())
	{
		return;
	}

	bLeaving = true;

	// 관리 중인 세션이 없으면 바로 메뉴로 이동
	if (!Sessions.IsValid() || Sessions->GetNamedSession(NAME_GameSession) == nullptr)
	{
		ReturnToMainMenu();
		return;
	}

	// 세션 정리 요청
	const bool bRequestStarted = Sessions->DestroySession(NAME_GameSession, FOnDestroySessionCompleteDelegate::CreateUObject(this, &UPDGameInstance::OnDestroySessionComplete));

	// 요청 실패
	if (!bRequestStarted)
	{
		bLeaving = false;
	}
}

FString UPDGameInstance::GetInviteCode() const
{
	FString Code;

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
	if (CreateProxy || bSearching || bJoining || bLeaving)
	{
		return false;
	}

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

void UPDGameInstance::OnFindComplete(bool bWasSuccessful)
{
	if (!bSearching)
	{
		return;
	}

	bSearching = false;

	// 방 검색 실패
	if (!bWasSuccessful || !SessionSearch.IsValid())
	{
		PendingInviteCode.Empty();
		SessionSearch.Reset();

		return;
	}

	// 방의 정보가 들어있는 객체 -> 그 중에서 초대 코드와 일치하는 방을 저장
	FOnlineSessionSearchResult FoundSession;
	int32 MatchCount = 0;

	for (const FOnlineSessionSearchResult& Result : SessionSearch->SearchResults)
	{
		if (!Result.IsValid())
		{
			continue;
		}

		FString Code;

		// 초대 코드와 일치한 방만 카운트
		if (Result.Session.SessionSettings.Get(InviteCodeKey, Code) && Code == PendingInviteCode)
		{
			FoundSession = Result;
			++MatchCount;
		}
	}

	PendingInviteCode.Empty();
	SessionSearch.Reset();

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

	JoinGame(0, FoundSession);
}

void UPDGameInstance::JoinGame(int32 LocalPlayerNum, const FOnlineSessionSearchResult& Result)
{
	if (!CanStartSessionOperation() || !Result.IsValid())
	{
		return;
	}

	APlayerController* PC = UGameplayStatics::GetPlayerController(this, LocalPlayerNum);
	if (!IsValid(PC))
	{
		return;
	}

	JoiningPlayerNum = LocalPlayerNum;
	bJoining = true;

	// 세션 참가 요청
	const bool bRequsetStarted = Sessions->JoinSession(LocalPlayerNum, NAME_GameSession, Result);

	// 요청 실패
	if (!bRequsetStarted)
	{

		bJoining = false;
	}
}

void UPDGameInstance::OnJoinComplete(FName SessionName, EOnJoinSessionCompleteResult::Type Result)
{
	if (!bJoining || SessionName != NAME_GameSession)
	{
		return;
	}

	bJoining = false;

	// 세션 참가 실패라면 return
	if (Result != EOnJoinSessionCompleteResult::Success)
	{
		return;
	}

	FString ConnectAddress;

	// 호스트의 주소를 받아냄
	const bool bHasAddress = Sessions->GetResolvedConnectString(SessionName, ConnectAddress);

	// 주소가 올바르지 않으면 return
	if (!bHasAddress || ConnectAddress.IsEmpty())
	{
		return;
	}

	APlayerController* PC = UGameplayStatics::GetPlayerController(this, JoiningPlayerNum);
	if (!IsValid(PC))
	{
		return;
	}

	// 게스트가 호스트의 주소로 접속 시도
	PC->ClientTravel(ConnectAddress, TRAVEL_Absolute);
}

void UPDGameInstance::OnInviteAccepted(bool bWasSuccessful, int32 LocalPlayerNum, TSharedPtr<const FUniqueNetId> UserId, const FOnlineSessionSearchResult& Result)
{
	if (!bWasSuccessful)
	{
		return;
	}

	JoinGame(LocalPlayerNum, Result);
}

void UPDGameInstance::OnDestroySessionComplete(FName SessionName, bool bWasSuccessful)
{
	if (!bLeaving || SessionName != NAME_GameSession)
	{
		return;
	}

	// 실패 결과를 받았고 실제 세션도 남아 있으면 재시도 가능하게 변경
	if (!bWasSuccessful && Sessions.IsValid() && Sessions->GetNamedSession(NAME_GameSession) != nullptr)
	{
		bLeaving = false;

		return;
	}

	ReturnToMainMenu();
}

void UPDGameInstance::ReturnToMainMenu()
{
	SessionSearch.Reset();
	PendingInviteCode.Empty();
	JoiningPlayerNum = 0;

	bSearching = false;
	bJoining = false;
	bLeaving = false;

	UGameplayStatics::OpenLevel(this, MainMenuLevelName, true);
}