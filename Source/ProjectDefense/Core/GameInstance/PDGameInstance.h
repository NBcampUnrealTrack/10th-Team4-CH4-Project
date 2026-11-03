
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
	virtual void Init() override;

	// Steam에 세션 생성 요청, 성공시 게임 맵을 리슨 서버로 open함
	UFUNCTION()
	void HostGame();

protected:
	// 세션 생성 요청 성공 시에 open할 맵 이름
	UPROPERTY(EditDefaultsOnly)
	FName InGameLevelName;

private:
	// 세션 생성 성공 시에 실행되는 함수
	UFUNCTION()
	void OnCreateSuccess();

	// 세션 생성 실패 시에 실행되는 함수
	UFUNCTION()
	void OnCreateFailure();

	// 세션 생성 요청의 성공/실패 결과를 알려주는 객체
	UPROPERTY()
	TObjectPtr<UCreateSessionCallbackProxyAdvanced> CreateProxy;
};
