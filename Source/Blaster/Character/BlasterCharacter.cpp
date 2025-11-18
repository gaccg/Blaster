// Fill out your copyright notice in the Description page of Project Settings.


#include "BlasterCharacter.h"
#include "GameFramework/SpringArmComponent.h" //吊臂组件头文件
#include "Camera/CameraComponent.h" //相机组件头文件
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/WidgetComponent.h"
#include "Components/CapsuleComponent.h" 
#include "Net/UnrealNetwork.h"
#include "Blaster/Weapon/Weapon.h"
#include "Blaster/BlasterComponents/CombatComponent.h"
//#include "Components/CapsuleComponent.h"
DEFINE_LOG_CATEGORY(LogBlaster);
// Sets default values
ABlasterCharacter::ABlasterCharacter()
{
 	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));//创建吊臂组件
	CameraBoom->SetupAttachment(GetMesh());//将吊臂组件附加到角色的网格体上))
	CameraBoom->TargetArmLength = 600.f;//设置吊臂的长度
	CameraBoom->bUsePawnControlRotation = true;//让吊臂跟随控制器的旋转

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));//创建跟随相机组件
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);//将相机附加到吊臂组件的末端
	FollowCamera->bUsePawnControlRotation = false;//相机不跟随控制器旋转,因为已经由吊臂处理了

	bUseControllerRotationYaw = false;//角色不跟随控制器的yaw旋转
	GetCharacterMovement()->bOrientRotationToMovement = true;//角色朝向移动方向

	OverheadWidget = CreateDefaultSubobject<UWidgetComponent>(TEXT("OverheadWidget"));
	OverheadWidget->SetupAttachment(RootComponent);

	Combat = CreateDefaultSubobject<UCombatComponent>(TEXT("Combat"));
	Combat->SetIsReplicated(true);//标记战斗组件为可同步，组件不需要注册，变量需要

	GetCharacterMovement()->NavAgentProps.bCanCrouch = true;//为角色开启蹲伏功能;
	
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECollisionChannel::ECC_Camera, ECollisionResponse::ECR_Ignore);//角色胶囊体忽略摄像机
	GetMesh()->SetCollisionResponseToChannel(ECollisionChannel::ECC_Camera, ECollisionResponse::ECR_Ignore);
}

// Called when the game starts or when spawned
void ABlasterCharacter::BeginPlay()
{
	Super::BeginPlay();
	
}

// Called every frame
void ABlasterCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

// Called to bind functionality to input
void ABlasterCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	//将按键输入绑定到对应的函数
	PlayerInputComponent->BindAxis("MoveForward", this, &ABlasterCharacter::MoveForward);
	PlayerInputComponent->BindAxis("MoveRight", this, &ABlasterCharacter::MoveRight);
	PlayerInputComponent->BindAxis("Turn", this, &ABlasterCharacter::Turn);
	PlayerInputComponent->BindAxis("LookUp", this, &ABlasterCharacter::LookUp);
	PlayerInputComponent->BindAction("Jump", IE_Pressed, this, &ACharacter::Jump);
	PlayerInputComponent->BindAction("Equip", IE_Pressed, this, &ABlasterCharacter::EquipButtonPressed);
	PlayerInputComponent->BindAction("Crouch", IE_Pressed, this, &ABlasterCharacter::CrouchButtonPressed);
	PlayerInputComponent->BindAction("Aim", IE_Pressed, this, &ABlasterCharacter::AimButtonPressed);
	PlayerInputComponent->BindAction("Aim", IE_Released, this, &ABlasterCharacter::AimButtonReleased);
	
}

void ABlasterCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION(ABlasterCharacter, OverlappingWeapon,COND_OwnerOnly);//选择要执行复制的变量及复制的对象
}

void ABlasterCharacter::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	if (Combat)
	{
		Combat->Character = this;//连接角色与战斗组件
	}
}

void ABlasterCharacter::MoveForward(float Value)
{
	if (Controller != nullptr && Value != 0.f)
	{
		const FRotator YawRotation(0.f, Controller->GetControlRotation().Yaw, 0.f);//获取控制器yaw旋转
		const FVector Direction(FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X));//从旋转中获取前向向量，即前进的方向
		AddMovementInput(Direction, Value);
	}
}

void ABlasterCharacter::MoveRight(float Value)
{
	const FRotator YawRotation(0.f, Controller->GetControlRotation().Yaw, 0.f);//获取控制器yaw旋转
	const FVector Direction(FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y));//从旋转中获取右向向量，即右侧移动的方向
	AddMovementInput(Direction, Value);
}

void ABlasterCharacter::Turn(float Value)
{
	AddControllerYawInput(Value);
}

void ABlasterCharacter::LookUp(float Value)
{
	AddControllerPitchInput(Value);
}

void ABlasterCharacter::EquipButtonPressed()
{
	UE_LOG(LogBlaster, Log, TEXT("e"));

	if (Combat)
	{
		
		if (HasAuthority())
		{
			Combat->EquipWeapon(OverlappingWeapon);//按下e装备武器，若有权限，则调用装备函数
		}
		else
		{
			ServerEquipButtonPressed();//若没有权限，则发送rpc，通知服务器为我们装备
		}

	}
}

void ABlasterCharacter::CrouchButtonPressed()
{
	UE_LOG(LogBlaster, Log, TEXT("xiadun"));
	if (bIsCrouched)
	{
		UnCrouch();
	}
	else
	{
		Crouch();
	}
}

void ABlasterCharacter::AimButtonPressed()
{
	if (Combat)
	{
		Combat->SetAiming(true);
	}
	
}

void ABlasterCharacter::AimButtonReleased()
{
	if (Combat)
	{
		Combat->SetAiming(false);
		
	}
}

void ABlasterCharacter::ServerEquipButtonPressed_Implementation()
{
	if (Combat)
	{
		Combat->EquipWeapon(OverlappingWeapon);//按下e装备武器，调用装备函数
		SetOverlappingWeapon(nullptr);
	}
}

void ABlasterCharacter::SetOverlappingWeapon(AWeapon* Weapon)
{
	if (OverlappingWeapon)
	{
		OverlappingWeapon->ShowPickupWidget(false);
	}
	OverlappingWeapon = Weapon;
	if (IsLocallyControlled())//OverlappingWeapon是复制的变量会同步到服务器，IsLocallyControlled()会返回是否是本地控制，此时就代表是服务器在控制
	{
		if (OverlappingWeapon)
		{
			OverlappingWeapon->ShowPickupWidget(true);
		}
	}
}

void ABlasterCharacter::OnRep_OverlappingWeapon(AWeapon* LastWeapon)//同步通知函数,引擎自动调用，而OnRep_可复制属性名，这样的函数命名会被认定为引擎需要自动调用的同步通知，因此为了区别引擎自动调用的同步通知
												 //与自定义的同步通知，通常自定义的同步通知函数不要加前缀OnRep_
{
	if (OverlappingWeapon)
	{
		OverlappingWeapon->ShowPickupWidget(true);
	}
	if (LastWeapon)
	{
		LastWeapon->ShowPickupWidget(false);
	}
}

bool ABlasterCharacter::IsWeaponEquipped()
{
	return (Combat && Combat->EquippedWeapon);//装备武器时返回真
}

bool ABlasterCharacter::IsAiming()
{
	return (Combat && Combat->bAiming);
}
