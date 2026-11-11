
#pragma once

#include "CoreMinimal.h"
#include "AdvancedFriendsGameInstance.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "Engine/EngineBaseTypes.h"
#include "PDGameInstance.generated.h"

DECLARE_MULTICAST_DELEGATE_TwoParams(FOnConnectionMessageChanged, const FText&, bool);

class UCreateSessionCallbackProxyAdvanced;
class FOnlineSessionSearch;

UENUM()
enum class ESessionState : uint8
{
	None,
	Finding,
	JoiningSession,
	ConnectingToServer,
	LeavingToMenu,
	CleaningInMenu
};

UCLASS()
class PROJECTDEFENSE_API UPDGameInstance : public UAdvancedFriendsGameInstance
{
	GENERATED_BODY()

public:
	virtual void Init() override;
	virtual void Shutdown() override;

public:
	// Steam에 세션 생성 요청, 성공시 게임 맵을 리슨 서버로 open함
	void HostGame();

	// 초대 코드를 이용해 게임 접속
	void FindGameByCode(const FString& Code);

	// 게스트가 종료 버튼 클릭 시 호출 & 방장이 나가면 모든 클라이언트가 호출 : 인게임에서 메인 메뉴로 나가기
	UFUNCTION(BlueprintCallable, Category = "Session")
	void LeaveGame();

	// 초대 코드 반환 (방이 없으면 빈 문자열)
	UFUNCTION(BlueprintPure, Category = "Session")
	FString GetInviteCode() const;

	// 연결 실패 사유 텍스트 반환
	const FText& GetConnectionError() const;

	// 연결 실패 사유 텍스트 초기화
	void ClearConnectionError();

	// 메인 메뉴로 돌아왔을 때 기존 세션 정보 삭제
	void CleanupSession();

	// 인게임 컨트롤러가 호출: 서버에 연결되었을 때
	void NotifyServerConnected();

private:
	// 방을 생성 & 검색 중이지도 않고 방에 들어가 있지도 않으면 true, 아니면 false
	bool CanStartSessionOperation() const;

	// 세션 생성 성공 시에 실행되는 함수
	UFUNCTION()
	void OnCreateSuccess();

	// 세션 생성 실패 시에 실행되는 함수
	UFUNCTION()
	void OnCreateFailure();

	// 검색 완료 시 실행되는 함수
	void OnFindComplete(bool bWasSuccessful);

	// 초대 코드 참가와 Steam 초대 참가에서 공통으로 사용하는 함수
	void JoinGame(int32 LocalPlayerNum, const FOnlineSessionSearchResult& Result);

	// 세션 참가 완료 시 실행되는 함수
	void OnJoinComplete(FName SessionName, EOnJoinSessionCompleteResult::Type Result);

	// Steam 초대 수락 시 실행되는 함수
	void OnInviteAccepted(bool bWasSuccessful, int32 LocalPlayerNum, TSharedPtr<const FUniqueNetId> UserId, const FOnlineSessionSearchResult& Result);

	// 실제 연결 실패 시 실행
	void OnConnectionNetworkFailure(UWorld* World, UNetDriver* NetDriver, ENetworkFailure::Type FailureType, const FString& ErrorString);

	// 세션 정리 완료 시 실행
	void OnDestroySessionComplete(FName SessionName, bool bWasSuccessful);

	// 임시 정보를 초기화하고 메인 메뉴로 이동
	void ReturnToMainMenu();

	// UI에 메시지 전용 창을 띄우라고 broadcast
	void ShowConnectionProgress(const FText& Message);

	// UI에 닫기 버튼을 포함한 실패 창을 띄우라고 broadcast
	void ShowConnectionFailure(const FText& Message);

	// 세션 정보 삭제
	void StartSessionCleanup(ESessionState CleanupState);

public:
	FOnConnectionMessageChanged OnConnectionMessageChanged;

protected:
	// 메인 메뉴 레벨 이름
	UPROPERTY(EditDefaultsOnly)
	FName MainMenuLevelName;

	// 세션 생성 요청 성공 시에 open할 레벨 이름
	UPROPERTY(EditDefaultsOnly)
	FName InGameLevelName;

private:
	ESessionState SessionState = ESessionState::None;

	const FName InviteCodeKey = FName(TEXT("PD_INVITE_CODE"));

	// 온라인 세션 관리 기능
	IOnlineSessionPtr Sessions;

	// 세션 생성 요청의 성공/실패 결과를 알려주는 객체
	UPROPERTY()
	TObjectPtr<UCreateSessionCallbackProxyAdvanced> CreateProxy;

	// 검색 조건과 검색 결과를 보관
	TSharedPtr<FOnlineSessionSearch> SessionSearch;

	// 등록한 완료 함수를 나중에 해제용
	FDelegateHandle FindCompleteHandle;
	FDelegateHandle JoinCompleteHandle;
	FDelegateHandle InviteAcceptedHandle;

	// Join할 때 로컬 플레이어 번호를 넘기기 위해 백업
	int32 JoiningPlayerNum = 0;

	// Join할 때 초대 코드 확인을 위해 백업
	FString PendingInviteCode;

	// 방 참가/생성 실패 사유 텍스트
	FText ConnectionError;
};
