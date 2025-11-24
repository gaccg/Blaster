// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameMode.h"
#include "BlasterGameMode.generated.h"

namespace MatchState
{
	extern BLASTER_API const FName Cooldown;//展示对局结果，展示倒计时，结束后退出游戏
}
/**
 * 
 */
UCLASS()
class BLASTER_API ABlasterGameMode : public AGameMode
{
	GENERATED_BODY()
public:
	ABlasterGameMode();
	virtual void Tick(float DeltaTime) override;
	virtual void PlayerEliminated(class ABlasterCharacter* ElimmedCharacter, class ABlasterPlayerController* VictimController, ABlasterPlayerController* AttackerController);
	virtual void RequestRespawn(ABlasterCharacter* ElimmedCharacter, AController* ELimmedController);//角色请求重生
	
	UPROPERTY(EditDefaultsOnly)
	float WarmupTime = 10.f;//热身时间

	UPROPERTY(EditDefaultsOnly)
	float MatchTime = 120.f;//游戏时长

	UPROPERTY(EditDefaultsOnly)
	float CooldownTime = 10.f;//比赛结束后的结算时长，倒计时完毕后退出游戏

	float LevelStartingTime = 0.f;//关卡开始时间
protected:
	virtual void BeginPlay() override;
	virtual void OnMatchStateSet() override;
private:
	float CountdownTime = 0.f;//倒计时时间
public:
	FORCEINLINE float GetCountdownTime() const{ return CooldownTime; }
};
