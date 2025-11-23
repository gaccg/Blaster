// Fill out your copyright notice in the Description page of Project Settings.


#include "Weapon.h"
#include "Components/WidgetComponent.h"
#include "Blaster/Character/BlasterCharacter.h"
#include "Net/UnrealNetwork.h"
#include "Animation/AnimationAsset.h"
#include "Components/SkeletalMeshComponent.h"
#include "Casing.h"
#include "Engine/SkeletalMeshSocket.h"
#include "Blaster/PlayerController/BlasterPlayerController.h"
// Sets default values
AWeapon::AWeapon()
{
	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;//开启复制功能，就可以将数据同步至服务器与其他客户端
	SetReplicateMovement(true);//同步移动数据

	WeaponMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("WeaponMesh"));
	SetRootComponent(WeaponMesh);
	WeaponMesh->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Block);//设置网格体对所有通道的反应为阻挡
	WeaponMesh->SetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn, ECollisionResponse::ECR_Ignore);//设置网格体忽略角色碰撞
	WeaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);//设置关闭碰撞功能(网络游戏中，类似道具拾取，开火等等重要的事情只在服务器上进行，在这里先设置好效果，在服务器上调用或打开功能）

	AreaSphere = CreateDefaultSubobject<USphereComponent>(TEXT("AreaSphere"));//创建球形交互范围
	AreaSphere->SetupAttachment(RootComponent);
	AreaSphere->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Ignore);
	AreaSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);//关闭碰撞权限，在服务器上打开
	
	PickupWidget = CreateDefaultSubobject<UWidgetComponent>(TEXT("PickupWidget"));//创建拾取小部件
	PickupWidget->SetupAttachment(RootComponent);//将部件附加到跟组件上
	
	
}

// Called when the game starts or when spawned
void AWeapon::BeginPlay()
{
	
	Super::BeginPlay();

	if (HasAuthority())
	{
		AreaSphere->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		AreaSphere->SetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn, ECollisionResponse::ECR_Overlap);
		//动态绑定区域球体的重叠事件，绑定进入和离开的回调函数。
		AreaSphere->OnComponentBeginOverlap.AddDynamic(this, &AWeapon::OnSphereOverlap);
		AreaSphere->OnComponentEndOverlap.AddDynamic(this, &AWeapon::OnSphereEndOverlap);
	}
	
	if (PickupWidget)
	{
		//不显示拾取小部件。
		PickupWidget->SetVisibility(false);
	}
}

void AWeapon::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

void AWeapon::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AWeapon, WeaponState);
	DOREPLIFETIME(AWeapon, Ammo);
}

void AWeapon::OnSphereOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	ABlasterCharacter* BlasterCharacter = Cast<ABlasterCharacter>(OtherActor);//将要重叠的actor设为角色
	if (BlasterCharacter)
	{
		BlasterCharacter->SetOverlappingWeapon(this);
	}
}

void AWeapon::OnSphereEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	ABlasterCharacter* BlasterCharacter = Cast<ABlasterCharacter>(OtherActor);
	if (BlasterCharacter)
	{
		BlasterCharacter->SetOverlappingWeapon(nullptr);//离开交互区，将武器指针置空
	}
}

void AWeapon::SpendRound()
{
	Ammo = FMath::Clamp(Ammo - 1, 0 , MagCapacity);
	SetHUDAmmo();
}
void AWeapon::OnRep_Ammo()//弹药被消耗时显示弹药
{
	BlasterOwnerCharacter = BlasterOwnerCharacter == nullptr ? Cast<ABlasterCharacter>(GetOwner()) : BlasterOwnerCharacter;
	SetHUDAmmo();
}

void AWeapon::OnRep_Owner()//武器被装备时显示武器弹药
{
	Super::OnRep_Owner();
	if (Owner == nullptr)
	{
		BlasterOwnerCharacter = nullptr;
		BlasterOwnerController = nullptr;
	}
	else
	{
		SetHUDAmmo();
	}
}

void AWeapon::SetHUDAmmo()
{
	BlasterOwnerCharacter = BlasterOwnerCharacter == nullptr ? Cast<ABlasterCharacter>(GetOwner()) : BlasterOwnerCharacter;
	if (BlasterOwnerCharacter)
	{
		BlasterOwnerController = BlasterOwnerController == nullptr ? Cast<ABlasterPlayerController>(BlasterOwnerCharacter->Controller) : BlasterOwnerController;
		if (BlasterOwnerController)
		{
			BlasterOwnerController->SetHUDWeaponAmmo(Ammo);
		}
	}
}

void AWeapon::SetWeaponState(EWeaponState State)
{
	WeaponState = State;
	switch (WeaponState)//根据装备状态切换相应属性
	{
	case EWeaponState::EWS_Equipped:
		ShowPickupWidget(false);//拾取武器后关闭拾取小部件
		AreaSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);//交互范围关闭碰撞
		WeaponMesh->SetSimulatePhysics(false);//关闭武器网格物理模拟
		WeaponMesh->SetEnableGravity(false);//关闭武器重力模拟 
		WeaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);//关闭武器碰撞
		break;
	case EWeaponState::EWS_Dropped:
		if (HasAuthority())
		{
			AreaSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);//交互范围开启查询通道
		}
		WeaponMesh->SetSimulatePhysics(true);//开启武器网格物理模拟
		WeaponMesh->SetEnableGravity(true);//开启武器重力模拟
		WeaponMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);//开启武器碰撞
		break;
	}
}

void AWeapon::OnRep_WeaponState()
{
	switch (WeaponState)//根据装备状态切换相应属性
	{
	case EWeaponState::EWS_Equipped:
		ShowPickupWidget(false);
		WeaponMesh->SetSimulatePhysics(false);//关闭武器网格物理模拟
		WeaponMesh->SetEnableGravity(false);//关闭武器重力模拟 
		WeaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);//关闭武器碰撞
		break;
	case EWeaponState::EWS_Dropped:
		WeaponMesh->SetSimulatePhysics(true);//开启武器网格物理模拟
		WeaponMesh->SetEnableGravity(true);//开启武器重力模拟
		WeaponMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);//开启武器碰撞
		break;
	}
}

void AWeapon::ShowPickupWidget(bool bShowWidget)
{
	if (PickupWidget)
	{
		PickupWidget->SetVisibility(bShowWidget);//以布尔值控制是否显示拾取小组件
	}
}

void AWeapon::Fire(const FVector& HitTarget)
{

	if (FireAnimation)
	{
		WeaponMesh->PlayAnimation(FireAnimation, false);//播放动画片段
	}

	if (CasingClass)
	{
		const USkeletalMeshSocket* AmmoEjectSocket = WeaponMesh->GetSocketByName(FName("AmmoEject"));//获取武器枪口插槽
		if (AmmoEjectSocket)
		{
			FTransform SocketTransform = AmmoEjectSocket->GetSocketTransform(WeaponMesh);//获取插槽变换矩阵
		
			UWorld* World = GetWorld();//UWorld是 UE 中管理 Actor 生成、关卡逻辑、时间的核心对象，所有SpawnActor操作必须通过UWorld执行。
			if (World)
			{
				World->SpawnActor < ACasing >(
					CasingClass,//指定要生成的抛射物类（蓝图可配置的TSubclassOf<AProjectile>）
					SocketTransform.GetLocation(),//抛射物的生成位置（枪口插槽的世界位置）
					SocketTransform.GetRotation().Rotator()//抛射物的生成旋转（指向目标的方向）
				);
			}
		}
	}
	SpendRound();//消耗弹药
}

void AWeapon::Dropped()
{
	SetWeaponState(EWeaponState::EWS_Dropped);
	FDetachmentTransformRules DetachRules(EDetachmentRule::KeepWorld, true);//创建分离设置
	WeaponMesh->DetachFromComponent(DetachRules);//将武器网格从附加状态分离
	SetOwner(nullptr);//武器拥有者指针置空
	BlasterOwnerCharacter = nullptr;
	BlasterOwnerController = nullptr;
}

void AWeapon::AddAmmo(int32 AmmoToAdd)
{
	Ammo = FMath::Clamp(Ammo - AmmoToAdd, 0, MagCapacity);
	SetHUDAmmo();
}

bool AWeapon::IsEmpty()
{
	return Ammo <= 0;
}





