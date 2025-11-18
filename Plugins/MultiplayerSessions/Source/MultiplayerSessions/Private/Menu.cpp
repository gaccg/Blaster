// Fill out your copyright notice in the Description page of Project Settings.


#include "Menu.h"
#include "Components/Button.h" 
#include "MultiplayerSessionsSubsystem.h"
#include "OnlineSessionSettings.h"
#include "OnlineSubsystem.h"

void UMenu::MenuSetup(int32 NumberOfPublicConnections , FString TypeOfMatch, FString LobbyPath)
{
	PathToLobby = FString::Printf(TEXT("%s?listen"), *LobbyPath);//将传入的大堂路径参数赋值给成员变量，并添加?listen参数
	NumPublicConnections = NumberOfPublicConnections;//将传入的最大连接数参数赋值给成员变量
	MatchType = TypeOfMatch;//将传入的游戏模式参数赋值给成员变量

	AddToViewport();
	SetVisibility(ESlateVisibility::Visible);
	SetIsFocusable(true);

	UWorld* World = GetWorld();
	if (World)
	{
		APlayerController* PlayerController = World->GetFirstPlayerController();
		if(PlayerController)
			{
			FInputModeUIOnly InputModeData;//创建UI输入模式
			InputModeData.SetWidgetToFocus(TakeWidget());//设置聚焦的控件
			InputModeData.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);//设置鼠标锁定行为为不锁定
			PlayerController->SetInputMode(InputModeData);//应用输入模式
			PlayerController->SetShowMouseCursor(true);
			}
	}
	UGameInstance* GameInstance = GetGameInstance();
	if (GameInstance)
	{
		MultiplayerSessionsSubsystem = GameInstance->GetSubsystem<UMultiplayerSessionsSubsystem>();//获取MultiplayerSessionSubsystem子系统，并赋值给成员变量 
	}

	if (MultiplayerSessionsSubsystem)//检查多人会话子系统的指针是否为空
	{
		MultiplayerSessionsSubsystem->MultiplayerOnCreateSessionComplete.AddDynamic(this, &ThisClass::OnCreateSession);//将回调函数绑定到在多人会话子系统上创建的自定义委托上
		MultiplayerSessionsSubsystem->MultiplayerOnFindSessionsComplete.AddUObject(this, &ThisClass::OnFindSessions);
		MultiplayerSessionsSubsystem->MultiplayerOnJoinSessionComplete.AddUObject(this, &ThisClass::OnJoinSession);
		MultiplayerSessionsSubsystem->MultiplayerOnDestroySessionComplete.AddDynamic(this, &ThisClass::OnDestroySession);
		MultiplayerSessionsSubsystem->MultiplayerOnStartSessionComplete.AddDynamic(this, &ThisClass::OnStartSession);
	}
}

bool UMenu::Initialize()//重写初始化函数
{
	if (!Super::Initialize())//调用父类的初始化函数
	{
		return false;//如果父类初始化失败，返回false
	}
	if (HostButton)
	{
		HostButton->OnClicked.AddDynamic(this, &ThisClass::HostButtonClicked);//绑定Host按钮点击事件
	}
	if (JoinButton)
	{
		JoinButton->OnClicked.AddDynamic(this, &ThisClass ::JoinButtonClicked);//绑定Join按钮点击事件
	}
	return true;
}

void UMenu::NativeDestruct()
{
	Super::NativeDestruct();//调用父类的销毁函数
	MenuTearDown();//调用菜单移除函数
}

void UMenu::OnCreateSession(bool bWasSuccessful)
{
	if (bWasSuccessful)
	{
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(
				-1,
				5.f,
				FColor::Green,
				FString::Printf(TEXT("Create Session Successful"))
			);
		}
		UWorld* World = GetWorld();
		if (World)
		{
			World->ServerTravel(*PathToLobby);//服务器旅行到大厅地图，使用?listen参数允许其他玩家连接)
		}
	}
	else
	{
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(
				-1,
				5.f,
				FColor::Red,
				FString::Printf(TEXT("Create Session Failed"))
			);
		}
		HostButton->SetIsEnabled(true);//如果创建会话失败，重新启用Host按钮
	}
}

void UMenu::OnFindSessions(const TArray<FOnlineSessionSearchResult>& SessionResults, bool bWasSuccessful)
{
	if(MultiplayerSessionsSubsystem == nullptr)//检查多人会话子系统的指针是否为空
	{
		return;
	}

	for (auto Result : SessionResults)//遍历找到的会话结果
	{
		FString SettingsValue;//声明一个字符串变量来保存会话设置值
		Result.Session.SessionSettings.Get(FName("MatchType"), SettingsValue);
		if (SettingsValue == MatchType)//检查找到的会话的游戏模式是否与所需的游戏模式匹配
		{
			if (MultiplayerSessionsSubsystem)
			{
				MultiplayerSessionsSubsystem->JoinSession(Result);//如果匹配，调用加入会话函数，传入找到的会话结果
				return;
			}
		}
	}

	if(!bWasSuccessful || SessionResults.Num() == 0 )//如果查找会话失败或没有找到任何会话
	{
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(
				-1,
				5.f,
				FColor::Red,
				FString::Printf(TEXT("Find Session Failed"))
			);
		}
		JoinButton->SetIsEnabled(true);//重新启用Join按钮
	}
}

void UMenu::OnJoinSession(EOnJoinSessionCompleteResult::Type Result)
{
	IOnlineSubsystem* Subsystem = IOnlineSubsystem::Get();//获取在线子系统
	if (Subsystem)
	{
		IOnlineSessionPtr SessionInterface = Subsystem->GetSessionInterface();//获取会话接口
		if (SessionInterface.IsValid())
		{
			FString Address;//声明一个字符串变量来保存会话地址
			SessionInterface->GetResolvedConnectString(NAME_GameSession, Address);//获取连接字符串
			APlayerController* PlayerController = GetGameInstance()->GetFirstLocalPlayerController();//获取玩家控制器
			if (PlayerController)
			{
				PlayerController->ClientTravel(Address, ETravelType::TRAVEL_Absolute);//让玩家控制器进行客户端旅行到指定地址
			}
		}
	}
	
	if (Result != EOnJoinSessionCompleteResult::Success)
	{
		JoinButton->SetIsEnabled(true);//如果加入会话不成功(这种情况发生在会话还存在，但退出时没人销毁它），重新启用Join按钮
	}
}



void UMenu::OnDestroySession(bool bWasSuccessful)
{

}

void UMenu::OnStartSession(bool bWasSuccessful)
{

}


void UMenu::HostButtonClicked()
{
	HostButton->SetIsEnabled(false);//禁用Host按钮，防止多次点击
	
	if (MultiplayerSessionsSubsystem)
	{
		MultiplayerSessionsSubsystem->CreateSession(NumPublicConnections, MatchType);//当Host按钮被点击时，调用创建会话函数，设置最大连接数为4，游戏模式为FreeForAll.
	}
}

void UMenu::JoinButtonClicked()
{
	JoinButton->SetIsEnabled(false);//禁用Join按钮，防止多次点击
	if (MultiplayerSessionsSubsystem)
	{
		MultiplayerSessionsSubsystem->FindSessions(10000);//当Join按钮被点击时，调用查找会话函数，设置最大搜索结果数为10000.
	}
		
}

void UMenu::MenuTearDown()//移除菜单
{
	RemoveFromParent();//将菜单从视口中移除
	UWorld* World = GetWorld();
	if (World)
	{
		APlayerController* PlayerController = World->GetFirstPlayerController();
		if (PlayerController)
		{
			FInputModeGameOnly InputModeData;//创建游戏输入模式
			PlayerController->SetInputMode(InputModeData);//应用游戏输入模式
			PlayerController->SetShowMouseCursor(false);//隐藏鼠标光标
		}
	}
}
