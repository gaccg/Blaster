// Fillout your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "BlasterCharacter.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogBlaster, Log, All);

UCLASS()
class BLASTER_API ABlasterCharacter : public ACharacter
{
	GENERATED_BODY()

	

public:
	
	ABlasterCharacter();
	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;//用来指定复制哪些属性、复制条件，想要使用复制功能必须重写此函数
	virtual void PostInitializeComponents() override;
protected:
	
	virtual void BeginPlay() override;

	//输入操作函数
	void MoveForward(float Value);
	void MoveRight(float Value);
	void Turn(float Value);
	void LookUp(float Value);
	void EquipButtonPressed();
	void CrouchButtonPressed();
	void AimButtonPressed();
	void AimButtonReleased();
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

	UPROPERTY(VisibleAnywhere)
	class UCombatComponent* Combat;//战斗组件类型变量

	UFUNCTION(Server, Reliable)
	void ServerEquipButtonPressed();//创建服务器rpc，客户端调用，服务器执行
	
public:
	void SetOverlappingWeapon(AWeapon* Weapon);//为overlapping weapon初始化设置变量
	bool IsWeaponEquipped();
	bool IsAiming();
	

};
