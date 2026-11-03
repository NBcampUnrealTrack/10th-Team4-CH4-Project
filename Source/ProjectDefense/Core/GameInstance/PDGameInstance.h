
#pragma once

#include "CoreMinimal.h"
#include "AdvancedFriendsGameInstance.h"
#include "PDGameInstance.generated.h"

class UCreateSessionCallbackProxyAdvanced;

UCLASS()
class PROJECTDEFENSE_API UPDGameInstance : public UAdvancedFriendsGameInstance
{
	GENERATED_BODY()

public:
	// Steam에 세션 생성 요청, 성공시 게임 맵을 리슨 서버로 open함
	UFUNCTION()
	void HostGame();
	void FindGameByCode(const FString& Code);

	// 초대 코드 가져오기 (방이 없으면 빈 문자열)
	UFUNCTION(BlueprintPure)
	FString GetInviteCode() const;

protected:
	// 방 찾기 성공 시 실행 -> 올바른 방이 유일하게 존재하면 Join 요청
	UFUNCTION(BlueprintCallable)
	void OnFindSuccess(const TArray<FBlueprintSessionResult>& Results);

	// 방 찾기 실패 시 실행
	UFUNCTION(BlueprintCallable)
	void OnFindFailure();

	UFUNCTION(BlueprintImplementableEvent)
	void OnCodeSessionFound(const FBlueprintSessionResult& Result);

	UFUNCTION(BlueprintImplementableEvent)
	void OnSessionSearchRequested();

private:
	// 방을 생성 & 검색 중이지도 않고 방에 들어가 있지도 않으면 true, 아니면 false
	bool CanStartSessionOperation() const;

	// 세션 생성 성공 시에 실행되는 함수
	UFUNCTION()
	void OnCreateSuccess();

	// 세션 생성 실패 시에 실행되는 함수
	UFUNCTION()
	void OnCreateFailure();

protected:
	// 세션 생성 요청 성공 시에 open할 맵 이름
	UPROPERTY(EditDefaultsOnly)

	FName InGameLevelName;

private:
	const FName InviteCodeKey = FName(TEXT("PD_INVITE_CODE"));

	// 세션 생성 요청의 성공/실패 결과를 알려주는 객체
	UPROPERTY()
	TObjectPtr<UCreateSessionCallbackProxyAdvanced> CreateProxy;

	bool bSearching = false;

	FString PendingInviteCode;
};
