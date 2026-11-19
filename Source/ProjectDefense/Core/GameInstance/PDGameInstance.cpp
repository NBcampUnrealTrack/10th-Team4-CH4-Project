
#include "PDGameInstance.h"

#include "CreateSessionCallbackProxyAdvanced.h"

#include "Engine/Engine.h"
#include "Engine/World.h"

#include "OnlineSubsystem.h"
#include "OnlineSubsystemUtils.h"
#include "OnlineSessionSettings.h"
#include "Online/OnlineSessionNames.h"
#include "Interfaces/OnlineIdentityInterface.h"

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

	// 네트워크 연결 실패 시 실행할 함수 연결
	if (GEngine)
	{
		GEngine->OnNetworkFailure().AddUObject(this, &UPDGameInstance::OnConnectionNetworkFailure);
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

	if (GEngine)
	{
		GEngine->OnNetworkFailure().RemoveAll(this);
	}

	Super::Shutdown();
}

void UPDGameInstance::HostGame()
{
	IOnlineSubsystem* Subsystem = IOnlineSubsystem::Get();

	if (!Subsystem || Subsystem->GetSubsystemName() != FName(TEXT("STEAM")))
	{
		ShowConnectionFailure(FText::FromString(TEXT("Steam에 연결되어 있지 않습니다.")));
		return;
	}

	const IOnlineIdentityPtr Identity = Subsystem->GetIdentityInterface();

	if (!Identity.IsValid() || Identity->GetLoginStatus(0) != ELoginStatus::LoggedIn)
	{
		ShowConnectionFailure(FText::FromString(TEXT("Steam 로그인 상태를 확인해 주세요.")));
		return;
	}

	if (!CanStartSessionOperation())
	{
		ShowConnectionFailure(FText::FromString(TEXT("온라인 기능을 사용할 수 없거나\n이미 세션 작업이 진행 중입니다.")));
		return;
	}

	if (InGameLevelName.IsNone())
	{
		ShowConnectionFailure(FText::FromString(TEXT("게임 레벨이 지정되지 않았습니다.")));
		return;
	}

	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!IsValid(PC))
	{
		ShowConnectionFailure(FText::FromString(TEXT("플레이어 정보를 가져오지 못했습니다.")));
		return;
	}

	// 12 자리 초대 코드 생성
	const FString InviteCode = FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(12).ToUpper();

	// 코드키를 설정 값으로 추가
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
		ShowConnectionFailure(FText::FromString(TEXT("방 생성 요청을 준비하지 못했습니다.")));
		return;
	}

	// 세션 생성 성공/실패 결과가 도착할 때 실행될 함수 바인딩
	CreateProxy->OnSuccess.AddDynamic(this, &UPDGameInstance::OnCreateSuccess);
	CreateProxy->OnFailure.AddDynamic(this, &UPDGameInstance::OnCreateFailure);

	ShowConnectionProgress(FText::FromString(TEXT("방 만드는 중...")));

	// 실제로 Steam에 세션 생성 요청 시작
	CreateProxy->Activate();
}

void UPDGameInstance::FindGameByCode(const FString& Code)
{
	// 이미 방 관련 작업을 하고 있으면 return
	if (!CanStartSessionOperation())
	{
		ShowConnectionFailure(FText::FromString(TEXT("온라인 기능을 사용할 수 없거나\n이미 세션 작업이 진행 중입니다.")));
		return;
	}

	const FString InputCode = Code.TrimStartAndEnd().ToUpper();

	// 코드가 12자리가 아니라면 return
	if (InputCode.Len() != 12)
	{
		ShowConnectionFailure(FText::FromString(TEXT("초대 코드는 12자리로 입력해 주세요.")));
		return;
	}

	// 추후 검증을 위해 코드를 임시 보관
	PendingInviteCode = InputCode;

	// 검색 조건과 결과를 담는 객체
	SessionSearch = MakeShared<FOnlineSessionSearch>();
	SessionSearch->MaxSearchResults = 100;
	SessionSearch->bIsLanQuery = false;
	SessionSearch->QuerySettings.Set(SEARCH_LOBBIES, true, EOnlineComparisonOp::Equals);

	SessionState = ESessionState::Finding;

	ShowConnectionProgress(FText::FromString(TEXT("방을 찾는 중...")));

	// 실제 검색 요청 (검색 결과가 나오면 OnFindComplete()가 실행됨)
	const bool bRequsetStarted = Sessions->FindSessions(0, SessionSearch.ToSharedRef());

	// 요청 실패
	if (!bRequsetStarted)
	{
		OnFindComplete(false);
	}
}

void UPDGameInstance::LeaveGame()
{
	if (!MainMenuLevelName.IsNone())
	{
		ClearConnectionError();
		StartSessionCleanup(ESessionState::LeavingToMenu);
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

const FText& UPDGameInstance::GetConnectionError() const
{
	return ConnectionError;
}

void UPDGameInstance::ClearConnectionError()
{
	ConnectionError = FText::GetEmpty();
}

void UPDGameInstance::CleanupSession()
{
	if (SessionState == ESessionState::LeavingToMenu)
	{
		SessionState = ESessionState::CleaningInMenu;
		return;
	}

	StartSessionCleanup(ESessionState::CleaningInMenu);
}

void UPDGameInstance::NotifyServerConnected()
{
	if (SessionState == ESessionState::ConnectingToServer)
	{
		SessionState = ESessionState::None;
	}
}

bool UPDGameInstance::CanStartSessionOperation() const
{
	// 방을 이미 생성 중이면 flase
	if (CreateProxy || SessionState != ESessionState::None)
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

	UGameplayStatics::OpenLevel(this, InGameLevelName, true, TEXT("listen"));
}

void UPDGameInstance::OnCreateFailure()
{
	CreateProxy = nullptr;

	ShowConnectionFailure(FText::FromString(TEXT("방 생성에 실패했습니다.\nSteam 로그인과 연결 상태를 확인해 주세요.")));
}

void UPDGameInstance::OnFindComplete(bool bWasSuccessful)
{
	if (SessionState != ESessionState::Finding)
	{
		return;
	}

	SessionState = ESessionState::None;

	// 방 검색 실패
	if (!bWasSuccessful || !SessionSearch.IsValid())
	{
		PendingInviteCode.Empty();
		SessionSearch.Reset();

		ShowConnectionFailure(FText::FromString(TEXT("방 검색에 실패했습니다.")));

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

	// 초대 코드와 일치하는 방이 없으면 return
	if (MatchCount == 0)
	{
		ShowConnectionFailure(FText::FromString(TEXT("검색 결과에서 해당 코드의 방을 찾지 못했습니다.")));
		return;
	}

	// 초대 코드와 일치하는 방이 여러개면 return
	if (MatchCount > 1)
	{
		ShowConnectionFailure(FText::FromString(TEXT("같은 코드의 방이 여러 개여서 참가할 수 없습니다.")));
		return;
	}

	// 초대 코드와 일치하는 방이 유일하면 Join
	JoinGame(0, FoundSession);
}

void UPDGameInstance::JoinGame(int32 LocalPlayerNum, const FOnlineSessionSearchResult& Result)
{
	// 이미 세션 관련 작업을 진행 중이라면 return
	if (!CanStartSessionOperation() || !Result.IsValid())
	{
		ShowConnectionFailure(FText::FromString(TEXT("현재 세션에 참가할 수 없거나\n방 정보가 유효하지 않습니다.")));
		return;
	}

	APlayerController* PC = UGameplayStatics::GetPlayerController(this, LocalPlayerNum);
	if (!IsValid(PC))
	{
		ShowConnectionFailure(FText::FromString(TEXT("플레이어 정보를 가져오지 못했습니다.")));
		return;
	}

	JoiningPlayerNum = LocalPlayerNum;
	SessionState = ESessionState::JoiningSession;

	ShowConnectionProgress(FText::FromString(TEXT("접속 중...")));

	// 세션 참가 요청 (결과가 나오면 OnJoinComplete()가 실행됨)
	const bool bRequsetStarted = Sessions->JoinSession(LocalPlayerNum, NAME_GameSession, Result);

	// 요청 실패
	if (!bRequsetStarted && SessionState == ESessionState::JoiningSession)
	{
		SessionState = ESessionState::None;

		ShowConnectionFailure(FText::FromString(TEXT("세션 참가 요청을 시작하지 못했습니다.")));
	}
}

void UPDGameInstance::OnJoinComplete(FName SessionName, EOnJoinSessionCompleteResult::Type Result)
{
	if (SessionState != ESessionState::JoiningSession || SessionName != NAME_GameSession)
	{
		return;
	}

	SessionState = ESessionState::None;

	// 세션 참가 실패라면 return
	if (Result != EOnJoinSessionCompleteResult::Success)
	{
		FText Reason;

		switch (Result)
		{
		case EOnJoinSessionCompleteResult::SessionIsFull:
			Reason = FText::FromString(TEXT("방이 가득 찼습니다."));
			break;
		case EOnJoinSessionCompleteResult::SessionDoesNotExist:
			Reason = FText::FromString(TEXT("방이 더 이상 존재하지 않습니다."));
			break;
		case EOnJoinSessionCompleteResult::CouldNotRetrieveAddress:
			Reason = FText::FromString(TEXT("호스트 접속 주소를 가져오지 못했습니다."));
			break;
		case EOnJoinSessionCompleteResult::AlreadyInSession:
			Reason = FText::FromString(TEXT("이미 해당 세션에 참가 중입니다."));
			break;
		default:
			Reason = FText::FromString(TEXT("세션 참가에 실패했습니다."));
			break;
		}

		ShowConnectionFailure(Reason);

		return;
	}

	FString ConnectAddress;

	// 호스트의 주소를 받아냄
	const bool bHasAddress = Sessions->GetResolvedConnectString(SessionName, ConnectAddress);

	// 주소가 올바르지 않으면 return
	if (!bHasAddress || ConnectAddress.IsEmpty())
	{
		CleanupSession();
		ShowConnectionFailure(FText::FromString(TEXT("호스트 접속 주소를 가져오지 못했습니다.")));
		return;
	}

	APlayerController* PC = UGameplayStatics::GetPlayerController(this, JoiningPlayerNum);
	if (!IsValid(PC))
	{
		CleanupSession();
		ShowConnectionFailure(FText::FromString(TEXT("플레이어 정보를 가져오지 못했습니다.")));
		return;
	}

	// 게스트가 호스트의 주소로 접속 시도
	SessionState = ESessionState::ConnectingToServer;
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

void UPDGameInstance::OnConnectionNetworkFailure(UWorld* World, UNetDriver* NetDriver, ENetworkFailure::Type FailureType, const FString& ErrorString)
{
	// 다른 게임 인스턴스에서 발생한 오류는 무시
	if (!World || World->GetGameInstance() != this)
	{
		return;
	}

	if (SessionState != ESessionState::ConnectingToServer)
	{
		return;
	}

	const FText Reason = FText::FromString(ErrorString.IsEmpty() ? TEXT("호스트에 접속하지 못했습니다.") : ErrorString);

	CleanupSession();
	ShowConnectionFailure(Reason);
}

void UPDGameInstance::OnDestroySessionComplete(FName SessionName, bool bWasSuccessful)
{
	const bool bOpenMenu = SessionState == ESessionState::LeavingToMenu;

	if (SessionName != NAME_GameSession)
	{
		return;
	}

	if (!bOpenMenu && SessionState != ESessionState::CleaningInMenu)
	{
		return;
	}

	SessionSearch.Reset();
	PendingInviteCode.Empty();
	JoiningPlayerNum = 0;
	SessionState = ESessionState::None;

	// 실패 결과를 받았고 실제 세션도 남아 있으면 재시도 가능하게 변경
	if (!bWasSuccessful && Sessions.IsValid() && Sessions->GetNamedSession(NAME_GameSession) != nullptr)
	{
		UE_LOG(LogTemp, Warning, TEXT("이전 Steam 세션을 정리하지 못했습니다."));
	}

	if (bOpenMenu)
	{
		ReturnToMainMenu();
	}
}

void UPDGameInstance::ReturnToMainMenu()
{
	UGameplayStatics::OpenLevel(this, MainMenuLevelName, true);
}

void UPDGameInstance::ShowConnectionProgress(const FText& Message)
{
	ConnectionError = FText::GetEmpty();

	// 접속 중이므로 닫기 버튼 숨김
	OnConnectionMessageChanged.Broadcast(Message, false);
}

void UPDGameInstance::ShowConnectionFailure(const FText& Message)
{
	ConnectionError = Message;

	// 실패했으므로 닫기 버튼 표시
	OnConnectionMessageChanged.Broadcast(ConnectionError, true);
}

void UPDGameInstance::StartSessionCleanup(ESessionState CleanupState)
{
	if (SessionState == ESessionState::LeavingToMenu ||
		SessionState == ESessionState::CleaningInMenu)
	{
		return;
	}

	SessionState = CleanupState;

	// 관리 중인 세션이 없으면 바로 메뉴로 이동
	if (!Sessions.IsValid() || Sessions->GetNamedSession(NAME_GameSession) == nullptr)
	{
		OnDestroySessionComplete(NAME_GameSession, true);
		return;
	}

	// 세션 정리 요청
	const bool bRequestStarted = Sessions->DestroySession(NAME_GameSession, FOnDestroySessionCompleteDelegate::CreateUObject(this, &UPDGameInstance::OnDestroySessionComplete));

	// 요청 실패
	if (!bRequestStarted)
	{
		OnDestroySessionComplete(NAME_GameSession, false);
	}
}
