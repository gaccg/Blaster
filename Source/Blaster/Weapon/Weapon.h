// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Components/SphereComponent.h"
#include "WeaponTypes.h"
#include "Weapon.generated.h"

UENUM(BlueprintType)//武器状态枚举
enum class EWeaponState : uint8
{
	EWS_Initial UMETA(DisplayName = "Initial State"),
	EWS_Equipped UMETA(DisplayName = "Equipped"),
	EWS_Dropped UMETA(DisplayName = "Dropped"),

	EWS_MAX UMETA(DisplayName = "DefaultMAX")
};
UCLASS()
class BLASTER_API AWeapon : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AWeapon();
	virtual void Tick(float DeltaTime) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	void ShowPickupWidget(bool bShowWidget);
	virtual void Fire(const FVector& HitTarget);
	virtual void OnRep_Owner() override;
	void SetHUDAmmo();
	void Dropped();
	void AddAmmo(int32 AmmoToAdd);
	//武器准星纹理变量
	UPROPERTY(EditAnywhere, Category = "Crosshairs")
	class UTexture2D* CrosshairsCenter;

	UPROPERTY(EditAnywhere, Category = "Crosshairs")
	UTexture2D* CrosshairsLeft;

	UPROPERTY(EditAnywhere, Category = "Crosshairs")
	UTexture2D* CrosshairsRight;

	UPROPERTY(EditAnywhere, Category = "Crosshairs")
	UTexture2D* CrosshairsTop;

	UPROPERTY(EditAnywhere, Category = "Crosshairs")
	UTexture2D* CrosshairsBottom;

	//瞄准镜变焦
	UPROPERTY(EditAnywhere)
	float ZoomedFOV = 30.f;

	UPROPERTY(EditAnywhere)
	float ZoomInterpSpeed = 20.f;

	UPROPERTY(EditAnywhere, Category = Combat)
	bool bAutomatic = true;//是否能够全自动开火

	UPROPERTY(EditAnywhere, Category = Combat)
	float FireDelay = 0.15;//开火间隔

	UPROPERTY(EditAnywhere)
	class USoundCue* EquipSound;//装备武器音效

protected:
	
	virtual void BeginPlay() override;

	UFUNCTION()
	virtual void OnSphereOverlap(//重叠事件函数
		UPrimitiveComponent* OverlappedComponent,// 1. OverlappedComponent：当前触发重叠的组件（自己的组件）
		AActor* OtherActor,						  // 2. OtherActor：与当前组件重叠的另一个Actor
		UPrimitiveComponent* OtherComp,	          // 3. OtherComp：对方Actor上参与重叠的组件
		int32 OtherBodyIndex,                    // 4. OtherBodyIndex：对方组件中碰撞体的索引（一个组件可能有多个碰撞体，如骨骼网格）
		bool bFromSweep,                          // 5. bFromSweep：是否通过“扫描（Sweep）”触发（如角色移动扫描到重叠）
		const FHitResult& SweepResult            //6.SweepResult：扫描结果（包含重叠位置、法线等信息，若bFromSweep为true有效）
	);
	UFUNCTION()
	void OnSphereEndOverlap(//重叠事件结束函数
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp, 
		int32 OtherBodyIndex
	);

private:
	UPROPERTY(VisibleAnywhere, Category = "Weapon Properties")
	USkeletalMeshComponent* WeaponMesh;//武器网格体

	UPROPERTY(VisibleAnywhere, Category = "Weapon Properties")
	class USphereComponent* AreaSphere;//球形组件，用于作为交互范围

	UPROPERTY(ReplicatedUsing = OnRep_WeaponState, VisibleAnywhere, Category = "Weapon Property")
	EWeaponState WeaponState;//武器状态属性

	UFUNCTION()
	void OnRep_WeaponState();

	UPROPERTY(VisibleAnywhere, Category = "Weapon Property")
	class UWidgetComponent* PickupWidget;//拾取提示文本组件

	UPROPERTY(EditAnywhere, Category = "Weapon Property")
	class UAnimationAsset* FireAnimation;

	UPROPERTY(EditAnywhere)
	TSubclassOf<class ACasing> CasingClass;

	UPROPERTY(EditAnywhere, ReplicatedUsing = OnRep_Ammo)
	int32 Ammo;//弹药数量

	UFUNCTION()
	void OnRep_Ammo();

	void SpendRound();//消耗弹药函数

	UPROPERTY(EditAnywhere)
	int32 MagCapacity;//弹夹容量

	UPROPERTY()
	class ABlasterCharacter* BlasterOwnerCharacter;

	UPROPERTY()
	class ABlasterPlayerController* BlasterOwnerController;

	UPROPERTY(EditAnywhere)
	EWeaponTypes WeaponType;//在蓝图选择武器类型

public:	
	void SetWeaponState(EWeaponState State);// 函数设置武器状态
	FORCEINLINE USphereComponent* GetAreaSphere() const { return AreaSphere; }
	FORCEINLINE USkeletalMeshComponent* GetWeaponMesh() const { return WeaponMesh; }//设置其他类访问武器骨骼网格体的接口函数
	FORCEINLINE float GetZoomedFOV() const { return ZoomedFOV; }
	FORCEINLINE float GetZoomInterpSpeed() const { return ZoomInterpSpeed; }
	bool IsEmpty();
	FORCEINLINE EWeaponTypes GetWeaponType() const { return WeaponType; }
	FORCEINLINE int32 GetAmmo() const { return Ammo; }
	FORCEINLINE int32 GetMagCapacity() const { return MagCapacity; }
};
