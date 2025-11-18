// Fill out your copyright notice in the Description page of Project Settings.

#include "MultiplayerSessionsSubsystem.h"
#include "OnlineSessionSettings.h"
#include "OnlineSubsystem.h"

UMultiplayerSessionsSubsystem::UMultiplayerSessionsSubsystem():
	//初始化委托变量，绑定回调函数
	CreateSessionCompleteDelegate(FOnCreateSessionCompleteDelegate::CreateUObject(this, &ThisClass::OnCreateSessionComplete)),
	FindSessionsCompleteDelegate(FOnFindSessionsCompleteDelegate::CreateUObject(this, &ThisClass::OnFindSessionsComplete)), 
	JoinSessionCompleteDelegate(FOnJoinSessionCompleteDelegate::CreateUObject(this, &ThisClass::OnJoinSessionComplete)), 
	DestroySessionCompleteDelegate(FOnDestroySessionCompleteDelegate::CreateUObject(this, &ThisClass::OnDestroySessionComplete)), 
	StartSessionCompleteDelegate(FOnStartSessionCompleteDelegate::CreateUObject(this, &ThisClass::OnStartSessionComplete))
{
	IOnlineSubsystem* Subsystem = IOnlineSubsystem::Get();//获取在线子系统
	if (Subsystem)
	{
		SessionInterface = Subsystem->GetSessionInterface();//获取会话接口,并赋值给成员变量
	}
}
 //创建请求
void UMultiplayerSessionsSubsystem::CreateSession(int32 NumpublicConnections, FString MatchType)
{
	if (!SessionInterface.IsValid())
	{
		return;
	}

	auto ExistingSession = SessionInterface->GetNamedSession(NAME_GameSession);//检查是否已经存在会话.如果房主退出游戏，原来的会话还存在，此时就要先销毁它，再创建新会话
	if (ExistingSession != nullptr)
	{
		bool CreateSessionOnDestroy = true;//如果存在会话，设置标记为真，表示销毁后要创建新会话
		LastNumPublicConnections = NumpublicConnections;//保存当前创建会话时的最大连接数
		LastMatchType = MatchType;//保存当前创建会话时的游戏模式	
		//SessionInterface->DestroySession(NAME_GameSession);//如果存在会话，先销毁它,销毁会话是异步的，所以要等销毁完成后才能创建新会话
		DestroySession();//调用自己定义的销毁会话函数，在销毁完成的回调函数中创建新会话
	}
	CreateSessionCompleteDelegateHandle = SessionInterface->AddOnCreateSessionCompleteDelegate_Handle(CreateSessionCompleteDelegate);

	LastSessionSettings = MakeShareable(new FOnlineSessionSettings());//创建一个会话设置对象，赋值给成员变量

	LastSessionSettings->bIsLANMatch = IOnlineSubsystem::Get()->GetSubsystemName() == "NULL" ? true : false;//获取子系统名，如果是null说明是局域网，为true，否则不是，返回false
	LastSessionSettings->NumPrivateConnections = NumpublicConnections;//以创建会话是的最大连接数参数设置最大连接数
	LastSessionSettings->bAllowJoinInProgress = true;
	LastSessionSettings->bAllowJoinViaPresence = true;
	LastSessionSettings->bShouldAdvertise = true;
	LastSessionSettings->bUsesPresence = true;
	LastSessionSettings->bUseLobbiesIfAvailable = true;
	LastSessionSettings->BuildUniqueId = 1;//设置构建唯一ID
	LastSessionSettings->Set(FName("MatchType"), MatchType, EOnlineDataAdvertisementType::ViaOnlineServiceAndPing);//以创建会话时的游戏模式参数设置游戏模式

	const ULocalPlayer* LocalPlayer = GetWorld()->GetFirstLocalPlayerFromController();//获取本地玩家
	if (!SessionInterface->CreateSession(*LocalPlayer->GetPreferredUniqueNetId(), NAME_GameSession, *LastSessionSettings))//它返回一个布尔值，用刚才设置的参数创建会话,检查创建是否成功
	{                      //注意，因为我们之前调用了销毁会话函数，而调用的信息是异步的，需要一些时间传达到服务器，才能
		                  //销毁会话，所以这里马上调用创建会话，之前那个会话可能还没有销毁，导致创建可能会失败
		SessionInterface->ClearOnCreateSessionCompleteDelegate_Handle(CreateSessionCompleteDelegateHandle);//如果创建失败，清除创建会话完成委托
		//广播自定义委托
		MultiplayerOnCreateSessionComplete.Broadcast(false);//广播创建会话失败
	}

}

void UMultiplayerSessionsSubsystem::FindSessions(int32 MaxSearchResults)
{
	if(!SessionInterface.IsValid())
	{
		return;
	}

	FindSessionsCompleteDelegateHandle = SessionInterface->AddOnFindSessionsCompleteDelegate_Handle(FindSessionsCompleteDelegate);//将委托添加到句柄

	LastSessionSearchSettings = MakeShareable(new FOnlineSessionSearch());//创建一个会话搜索对象，赋值给成员变量
	LastSessionSearchSettings->MaxSearchResults = MaxSearchResults;//以查找会话时的最大搜索结果参数设置最大搜索结果数
	LastSessionSearchSettings->bIsLanQuery = IOnlineSubsystem::Get()->GetSubsystemName() == "NULL" ? true : false;//获取子系统名，如果是null说明是局域网，为true，否则不是，返回false
	LastSessionSearchSettings->QuerySettings.Set(FName("SEARCH_PRESENCE"), true, EOnlineComparisonOp::Equals);//设置查询参数，搜索有在线状态的会话

	const ULocalPlayer* LocalPlayer = GetWorld()->GetFirstLocalPlayerFromController();//获取本地玩家
	if (!SessionInterface->FindSessions(*LocalPlayer->GetPreferredUniqueNetId(), LastSessionSearchSettings.ToSharedRef()))//以本地玩家的唯一网络ID和搜索设置开始查找会话,检查查找是否成功
	{
		SessionInterface->ClearOnFindSessionsCompleteDelegate_Handle(FindSessionsCompleteDelegateHandle);//如果查找失败，清除查找会话完成委托

		MultiplayerOnFindSessionsComplete.Broadcast(TArray<FOnlineSessionSearchResult>(), false);//广播查找会话失败
	}
}

void UMultiplayerSessionsSubsystem::JoinSession(const FOnlineSessionSearchResult& SessionResult)
{
	if(!SessionInterface.IsValid())
	{
		MultiplayerOnJoinSessionComplete.Broadcast(EOnJoinSessionCompleteResult::UnknownError);
		return;
	}

	JoinSessionCompleteDelegateHandle = SessionInterface->AddOnJoinSessionCompleteDelegate_Handle(JoinSessionCompleteDelegate);//将委托添加到句柄

	const ULocalPlayer* LocalPlayer = GetWorld()->GetFirstLocalPlayerFromController();//获取本地玩家,即谁要加入会话
	if (!SessionInterface->JoinSession(*LocalPlayer->GetPreferredUniqueNetId(), NAME_GameSession, SessionResult))//调用加入会话函数,检查加入是否成功
	{
		SessionInterface->ClearOnJoinSessionCompleteDelegate_Handle(JoinSessionCompleteDelegateHandle);//如果加入失败，清除加入会话完成委托
		MultiplayerOnJoinSessionComplete.Broadcast(EOnJoinSessionCompleteResult::UnknownError);//广播加入会话失败
	}
}

void UMultiplayerSessionsSubsystem::DestroySession()//用自己自定义的销毁函数调用会话接口的销毁函数，那么我们就可以得到销毁完成的结果，从而在回调中创建新会话
{
	if(!SessionInterface.IsValid())
	{
		MultiplayerOnDestroySessionComplete.Broadcast(false);
		return;
	}

	DestroySessionCompleteDelegateHandle = SessionInterface->AddOnDestroySessionCompleteDelegate_Handle(DestroySessionCompleteDelegate);//将委托添加到句柄
	if (!SessionInterface->DestroySession(NAME_GameSession))//调用销毁会话函数,检查销毁是否成功
	{
		SessionInterface->ClearOnDestroySessionCompleteDelegate_Handle(DestroySessionCompleteDelegateHandle);//如果销毁失败，清除销毁会话完成委托
		MultiplayerOnDestroySessionComplete.Broadcast(false);//广播销毁会话失败
	}
	MultiplayerOnDestroySessionComplete.Broadcast(true);//广播销毁会话成功
}

void UMultiplayerSessionsSubsystem::StartSession()
{

}

//委托回调函数实现
void UMultiplayerSessionsSubsystem::OnCreateSessionComplete(FName SessionName, bool bWasSuccessful)
{
	if (SessionInterface)
	{
		SessionInterface->ClearOnCreateSessionCompleteDelegate_Handle(CreateSessionCompleteDelegateHandle);//创建会话的句柄使用完毕后，在他的回调函数中解除绑定
	}
	MultiplayerOnCreateSessionComplete.Broadcast(bWasSuccessful);//只有会话创建结果为真，才会调用这个委托函数，所以这个结果为真，也就是创建成功，然后广播创建会话结果
}

void  UMultiplayerSessionsSubsystem::OnFindSessionsComplete(bool bWasSuccessful)
{
	if (SessionInterface)
	{
		SessionInterface->ClearOnFindSessionsCompleteDelegate_Handle(FindSessionsCompleteDelegateHandle);//查找会话的句柄使用完毕后，在他的回调函数中解除绑定
	}

	if(LastSessionSearchSettings->SearchResults.Num() <= 0)//检查搜索结果数组的数量是否小于等于0
	{
		MultiplayerOnFindSessionsComplete.Broadcast(TArray<FOnlineSessionSearchResult>(), false);//如果没有搜索到任何会话，广播查找会话失败
		return;
	}

	MultiplayerOnFindSessionsComplete.Broadcast(LastSessionSearchSettings->SearchResults, bWasSuccessful);//广播查找会话结果
}

void UMultiplayerSessionsSubsystem::OnJoinSessionComplete(FName SessionName, EOnJoinSessionCompleteResult::Type Result)
{
	if (SessionInterface)
	{
		SessionInterface->ClearOnJoinSessionCompleteDelegate_Handle(JoinSessionCompleteDelegateHandle);//加入会话的句柄使用完毕后，在他的回调函数中解除绑定
	}
	MultiplayerOnJoinSessionComplete.Broadcast(Result);//广播加入会话结果
}

void UMultiplayerSessionsSubsystem::OnDestroySessionComplete(FName SessionName, bool bWasSuccessful)
{
	if(SessionInterface)
	{
		SessionInterface->ClearOnDestroySessionCompleteDelegate_Handle(DestroySessionCompleteDelegateHandle);//销毁会话的句柄使用完毕后，在他的回调函数中解除绑定
	} 
	if(bWasSuccessful && bCreateSessionOnDestroy)//检查销毁会话是否成功，并且标记是否在销毁会话后创建新会话
	{
		bCreateSessionOnDestroy = false;//重置标记
		CreateSession(LastNumPublicConnections, LastMatchType);//调用创建会话函数，传入上次创建会话时的最大连接数和游戏模式参数
	}
	MultiplayerOnDestroySessionComplete.Broadcast(bWasSuccessful);//广播销毁会话结果
}

void UMultiplayerSessionsSubsystem::OnStartSessionComplete(FName SessionName, bool bWasSuccessful)
{

}