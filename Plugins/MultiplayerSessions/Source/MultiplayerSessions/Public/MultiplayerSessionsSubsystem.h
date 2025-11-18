// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Interfaces/OnlineSessionInterface.h"

#include "MultiplayerSessionsSubsystem.generated.h"

/**
 * 
 */

 //声明我们的自定义代理，用来绑定菜单类的回调.绑定动态多播的所有函数必须是UFUNCTION
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMultiplayerOnCreateSessionComplete, bool, bWasSuccessful);
DECLARE_MULTICAST_DELEGATE_TwoParams(FMultiplayerOnFindSessionsComplete, const TArray<FOnlineSessionSearchResult>& SessionResults, bool bWasSuccessful);
DECLARE_MULTICAST_DELEGATE_OneParam(FMultiplayerOnJoinSessionComplete, EOnJoinSessionCompleteResult::Type Result);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMultiplayerOnDestroySessionComplete, bool, bWasSuccessful);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMultiplayerOnStartSessionComplete, bool, bWasSuccessful);

UCLASS()
class MULTIPLAYERSESSIONS_API UMultiplayerSessionsSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
public:

	UMultiplayerSessionsSubsystem();//构造函数

	//用来处理会话功能，菜单类的按钮会调用这些函数
	void CreateSession(int32 NumpublicConnections, FString MatchType);//创建会话,通过参数设置最大连接数和游戏模式
	void FindSessions(int32 MaxSearchResults);//查找会话,通过参数设置最大搜索结果数
	void JoinSession(const FOnlineSessionSearchResult& SessionResult);//加入会话,通过参数设置要加入的会话结果
	void DestroySession();//销毁会话
	void StartSession();//开始会话

	//创建我们自定义的代理变量,用来在菜单类中绑定回调函数
	FMultiplayerOnCreateSessionComplete MultiplayerOnCreateSessionComplete;
	FMultiplayerOnFindSessionsComplete MultiplayerOnFindSessionsComplete;
	FMultiplayerOnJoinSessionComplete MultiplayerOnJoinSessionComplete;
	FMultiplayerOnDestroySessionComplete MultiplayerOnDestroySessionComplete;
	FMultiplayerOnStartSessionComplete MultiplayerOnStartSessionComplete;


protected:

	//委托回调函数
	void OnCreateSessionComplete(FName SessionName, bool bWasSuccessful);//创建会话完成回调
	void OnFindSessionsComplete(bool bWasSuccessful);//查找会话完成回调
	void OnJoinSessionComplete(FName SessionName, EOnJoinSessionCompleteResult::Type Result);//加入会话完成回调
	void OnDestroySessionComplete(FName SessionName, bool bWasSuccessful);//销毁会话完成回调
	void OnStartSessionComplete(FName SessionName, bool bWasSuccessful);//开始会话完成回调

private:

	IOnlineSessionPtr SessionInterface;//会话接口指针类变量
	TSharedPtr<FOnlineSessionSettings> LastSessionSettings;
	TSharedPtr<FOnlineSessionSearch> LastSessionSearchSettings;

	//委托变量
	FOnCreateSessionCompleteDelegate CreateSessionCompleteDelegate;//创建会话完成委托
	FDelegateHandle CreateSessionCompleteDelegateHandle;//创建会话完成委托句柄
	FOnFindSessionsCompleteDelegate FindSessionsCompleteDelegate;//查找会话完成委托
	FDelegateHandle FindSessionsCompleteDelegateHandle;//查找会话完成委托句柄
	FOnJoinSessionCompleteDelegate JoinSessionCompleteDelegate;//加入会话完成委托
	FDelegateHandle JoinSessionCompleteDelegateHandle;//加入会话完成委托句柄
	FOnDestroySessionCompleteDelegate DestroySessionCompleteDelegate;//销毁会话完成委托
	FDelegateHandle DestroySessionCompleteDelegateHandle;//销毁会话完成委托句柄
	FOnStartSessionCompleteDelegate StartSessionCompleteDelegate;//开始会话完成委托

	bool bCreateSessionOnDestroy{ false };//标记是否在销毁会话后创建新会话
	int32 LastNumPublicConnections;//保存上次创建会话时的最大连接数
	FString LastMatchType;//保存上次创建会话时的游戏模式
};
