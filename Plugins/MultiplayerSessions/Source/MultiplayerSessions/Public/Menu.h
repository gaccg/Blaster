// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "Menu.generated.h"

/**
 * 
 */
UCLASS()
class MULTIPLAYERSESSIONS_API UMenu : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable)
	void MenuSetup(int32 NumberOfPublicConnections = 4, FString TypeOfMatch = FString(TEXT("FreeForAll")), FString LobbyPath = FString(TEXT("/Game/ThirdPerson/Lobby")));//菜单设置函数，带默认参数

protected:
	virtual bool Initialize() override;
	virtual void NativeDestruct() override;//重写销毁函数

	//用于在多人会话子系统中的自定义的委托的回调函数
	UFUNCTION()
	void OnCreateSession(bool bWasSuccessful);//创建会话完成回调函数
	void OnFindSessions(const TArray<FOnlineSessionSearchResult>& SessionResults, bool bWasSuccessful);//查找会话完成回调函数
	void OnJoinSession(EOnJoinSessionCompleteResult::Type Result);//加入会话完成回调函数
	UFUNCTION()
	void OnDestroySession(bool bWasSuccessful);//销毁会话完成回调函数
	UFUNCTION()
	void OnStartSession(bool bWasSuccessful);//开始会话完成回调函数

private:

	UPROPERTY(meta = (BindWidget))//绑定UI中的Host按钮
	class UButton* HostButton;
	UPROPERTY(meta = (BindWidget))
	UButton* JoinButton;

	UFUNCTION()//声明Host按钮点击事件函数
	void HostButtonClicked();

	UFUNCTION()
	void JoinButtonClicked();

	void MenuTearDown();
	
	class UMultiplayerSessionsSubsystem* MultiplayerSessionsSubsystem;//声明一个指向MultiplayerSessionSubsystem的指针，用来保存多人会话子系统，得到赋值后可以调用相关的会话功能
	int32 NumPublicConnections{ 4 };//最大连接数
	FString MatchType{ TEXT("FreeForAll") };//游戏模式
	FString PathToLobby{ TEXT("") };
};
