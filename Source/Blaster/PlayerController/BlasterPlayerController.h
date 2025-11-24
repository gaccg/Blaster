// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "BlasterPlayerController.generated.h"

/**
 * 
 */
UCLASS()
class BLASTER_API ABlasterPlayerController : public APlayerController
{
	GENERATED_BODY()
public:
	void SetHUDHealth(float Health, float MaxHealth);
	void SetHUDScore(float Score);
	void SetHUDDefeats(int32 Defeats);
	void SetHUDWeaponAmmo(int32 Ammo);
	void SetHUDCarriedAmmo(int32 Ammo);
	void SetHUDMatchCountdown(float CountdownTime);
	void SetHUDAnnouncementCountdown(float CountdownTime);
	virtual void OnPossess(APawn* InPawn);
	virtual void Tick(float DeltaTime) override;

	void CheckTimeSync(float DeltaTime);
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual float GetServerTime();
	virtual void ReceivedPlayer() override;//这个函数时客户端最早能获取服务器时间的节点，因此在这个函数中同步时间
	void OnMatchStateSet(FName State);
	void HandleMatchHasStarted();
	void HandleCooldown();
protected:
	virtual void BeginPlay() override;
	void SetHUDTime();
	void PollInit();
	//同步客户端与服务器时间

	UFUNCTION(Server, Reliable)
	void ServerRequestServerTime(float TimeOfClientRequest);//客户端发往服务器的时间

	UFUNCTION(Client, Reliable)
	void ClientRequestServerTime(float TimeOfClientRequest, float TimeServerReceivedClientRequest);//服务器返回客户端数据的时间

	float ClientServerDelta = 0.f;//客户端与服务器时间差

	UPROPERTY(EditAnywhere, Category = "Time")
	float TimeSynaFrequency = 5.f;//同步频率，每个五秒同步一次

	float TimeSyncRunningTime = 0.f;//记录上一次同步时间过了多久

	UFUNCTION(Server, Reliable)//控制器要知道比赛处于哪个状态
	void ServerCheckMatchState();

	UFUNCTION(Client, Reliable)
	void ClientJoinMidGame(FName StateOfMatch, float Warmup, float Match, float Cooldown, float StartingTime);//如果客户端是在游戏中途加入游戏的，那么客户端需要同步服务器的相关数据
private:
	UPROPERTY()
	class ABlasterHUD* BlasterHUD;

	UPROPERTY()
	class ABlasterGameMode* BlasterGameMode;
	float MatchTime = 0.f;//游戏时长
	float WarmupTime = 0.f;
	float CooldownTime = 0.f;
	float LevelStartingtime = 0.f;
	uint32 CountdownInt = 0.f;

	UPROPERTY(ReplicatedUsing = OnRep_MatchState)
	FName MatchState;// 跟踪比赛状态，根据不同状态实现不同逻辑，如热身状态时不显示HUD

	UFUNCTION()
	void OnRep_MatchState();

	UPROPERTY()
	class UCharacterOverlay* CharacterOverlay;//轮询characteroverlay是否初始化完毕，然后调用设置hud相关函数，否则hud不会正常显示
	bool bInitializeCharacterOverlay = false;//存储轮询后是否成功设置hud值，如果不成功，就保存相关值，继续轮询尝试设置

	float HUDHealth;
	float HUDMaxHealth;
	float HUDScore;
	int32 HUDDefeats;

};
