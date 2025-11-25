// Fillout your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Blaster/BlasterTypes/TurnInPlace.h"
#include "Blaster/Interfaces/InteractWithCrosshairsInterface.h"//接口类
#include "Components/TimelineComponent.h"
#include "Blaster/BlasterTypes/CombatState.h"
#include "BlasterCharacter.generated.h"


UCLASS()
class BLASTER_API ABlasterCharacter : public ACharacter , public IInteractWithCrosshairsInterface
{
	GENERATED_BODY()

public:
	
	ABlasterCharacter();
	virtual void Tick(float DeltaTime) override;
	void RotateInPlace(float DeltaTime);
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;//用来注册复制哪些属性、复制条件，想要使用复制功能必须重写此函数
	virtual void PostInitializeComponents() override;
	void PlayFireMontage(bool bAiming);
	void PlayReloadMontage();
	void PlayElimMontage();
	virtual void OnRep_ReplicatedMovement() override;//当actor移动时调用此函数
	void Elim();
	UFUNCTION(NetMulticast, Reliable)
	void MulticastElim();
	virtual void Destroyed() override;

	UPROPERTY(Replicated)
	bool bDisableGameplay = false;
protected:
	
	virtual void BeginPlay() override;

	void UpdateHUDHealth();

	//输入操作函数
	void MoveForward(float Value);
	void MoveRight(float Value);
	void Turn(float Value);
	void LookUp(float Value);
	void EquipButtonPressed();
	void CrouchButtonPressed();
	void AimButtonPressed();
	void AimButtonReleased();
	void AimOffset(float DeltaTime);
	void CalculateAO_Pitch();
	void SimProxiesTurn();
	virtual void Jump() override;
	void FireButtonPressed();
	void FireButtonReleased();
	void ReloadButtonPressed();

	void PlayHitReactMontage();
	UFUNCTION()
	void ReceiveDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType, class AController* InstigatorController, AActor* DamageCauser);
	//轮询所有相关类并初始化HUD
	void PollInit();
private:

	UPROPERTY(VisibleAnyWhere, Category = Camera)
	class USpringArmComponent* CameraBoom;

	UPROPERTY(VisibleAnywhere, Category = Camera)
	class UCameraComponent* FollowCamera;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (AllowPrivateAccess = "true"))
	class UWidgetComponent* OverheadWidget;

	UPROPERTY(ReplicatedUsing = OnRep_OverlappingWeapon)
	class AWeapon* OverlappingWeapon;//网络同步

	UFUNCTION()
	void OnRep_OverlappingWeapon(AWeapon* LastWeapon);//复制时自动调用的回调函数,而且此函数不会在服务器服务器中调用,参数只能是被复制变量类型的参数 

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, meta = (AllowPrivateAccess = "true"))
	class UCombatComponent* Combat;//战斗组件类型变量

	UFUNCTION(Server, Reliable)
	void ServerEquipButtonPressed();//创建服务器rpc，客户端调用，服务器执行

	float AO_Yaw;
	float InterpAO_Yaw;
	float AO_Pitch;
	FRotator StartingAimRotation;

	ETurningInPlace TurningInPlace;//转身枚举
	void TurnInPlace(float DeltaTime);//计算转身方向
	 
	//动画片段
	UPROPERTY(EditAnywhere, Category = Combat)
	class UAnimMontage* FireWeaponMontage;

	UPROPERTY(EditAnywhere, Category = Combat)
	UAnimMontage* ReloadMontage;

	UPROPERTY(EditAnywhere, Category = Combat)
	UAnimMontage* HitReactMontage;

	UPROPERTY(EditAnywhere, Category = Combat)
	UAnimMontage* ElimMontage;

	void HideCameraIfCharacterClose();

	UPROPERTY(EditAnywhere)
	float CameraThreshold = 200.f;//判定摄像机与角色距离多远，确定隐藏角色的阈值

	bool bRotateRootBone;
	float TurnThreshold = 0.5f;
	FRotator ProxyRotationLastFrame;
	FRotator ProxyRotation;
	float ProxyYaw;//代理角色的偏航
	float TimeSinceLastMovementReplication;//记录角色距离上次移动的时间
	float CalculateSpeed();

	//玩家生命值

	UPROPERTY(EditAnywhere, Category = "Play Stats")
	float MaxHealth = 100.f;

	UPROPERTY(ReplicatedUsing = OnRep_Health, VisibleAnywhere, Category = "Play Stats")
	float Health = 100.f;

	UFUNCTION()
	void OnRep_Health();
	
	UPROPERTY()
	class ABlasterPlayerController* BlasterPlayerController;

	bool bElimmed = false;

	FTimerHandle ElimTimer;
	UPROPERTY(EditDefaultsOnly)
	float ElimDelay = 3.f;
	void ElimTimerFinished();

	//溶解效果
	UPROPERTY(VisibleAnywhere )
	UTimelineComponent* DissolveTimeline;//时间线组件

	FOnTimelineFloat DissolveTrack;//浮点型轨道，是一个动态委托
	UPROPERTY(EditAnywhere)
	UCurveFloat* DissolveCurve;//曲线 

	UFUNCTION()
	void UpdateDissolveMaterial(float DissolveValue);//用于接收更新值的回调
	void StartDissolve();

	UPROPERTY(VisibleAnywhere, Category = Elim) 
	UMaterialInstanceDynamic* DynamicDissolveMaterialInstance;//运行时可动态改变的动态材质实例

	UPROPERTY(EditAnywhere, Category = Elim)
	UMaterialInstance* DissolveMaterialInstance;//材质实例

	//淘汰机器人
	UPROPERTY(EditAnywhere)
	UParticleSystem* ElimBotEffect;//是一个容器,定义粒子效果的静态配置参数

	UPROPERTY(VisibleAnywhere)
	UParticleSystemComponent* ElimBotComponent;//是载体,将UParticleSystem资源实例化到场景中

	UPROPERTY(EditAnywhere)
	class USoundCue* ElimBotSound;

	UPROPERTY()
	class ABlasterPlayerState* BlasterPlayerState;
public:
	void SetOverlappingWeapon(AWeapon* Weapon);//为overlapping weapon初始化设置变量
	bool IsWeaponEquipped();
	bool IsAiming();
	FORCEINLINE float GetAO_Yaw() const { return AO_Yaw; }//向外公开可以获取变量的函数
	FORCEINLINE float GetAO_Pitch() const { return AO_Pitch; }
	AWeapon* GetEquippedWeapon();//设置函数让其它类能够访问到角色装备的武器
	FORCEINLINE ETurningInPlace GetTurningInPlace() const { return TurningInPlace; }
	FVector GetHitTarget() const;
	FORCEINLINE UCameraComponent* GetFollowCamera() const { return FollowCamera; }
	FORCEINLINE bool ShouldRotateRootBone() const { return bRotateRootBone; }
	FORCEINLINE bool IsElimmed() const { return bElimmed; }
	FORCEINLINE float GetHealth() const{ return Health; }
	FORCEINLINE float GetMaxHealth() const{ return MaxHealth; }
	ECombatState GetCombatState() const;
	FORCEINLINE UCombatComponent* GetCombat() const { return Combat; }
	FORCEINLINE bool GetDisableGameplay() const { return bDisableGameplay; }
};
