// Fill out your copyright notice in the Description page of Project Settings.


#include "BlasterAnimInstance.h"
#include "BlasterCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/KismetMathLibrary.h"

void UBlasterAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();

	BlasterCharacter = Cast<ABlasterCharacter>(TryGetPawnOwner());//将拥有此动画实例的Pawn转换为ABlasterCharacter类型，并赋值给BlasterCharacter指针，即绑定角色与动画实例
}

void UBlasterAnimInstance::NativeUpdateAnimation(float DeltaTime)
{
	Super::NativeUpdateAnimation(DeltaTime);

	if (BlasterCharacter == nullptr)//因为更新动画函数每帧都会调用，所以要确保在绑定角色成功
	{
		BlasterCharacter = Cast<ABlasterCharacter>(TryGetPawnOwner());
	}
	if (BlasterCharacter == nullptr) return;

	FVector Velocity = BlasterCharacter->GetVelocity();//获取角色速度
	Velocity.Z = 0.f;//将速度转换为2d平面速度
	Speed = Velocity.Size();//将速度保存到成员变量中

	bIsInAir = BlasterCharacter->GetCharacterMovement()->IsFalling();
	bIsAccelerating = BlasterCharacter->GetCharacterMovement()->GetCurrentAcceleration().Size() > 0.f ? true : false;
	bWeaponEquipped = BlasterCharacter->IsWeaponEquipped();//获取角色是否装备了武器
	bIsCrouched = BlasterCharacter->bIsCrouched;//获取下蹲状态
	bAiming = BlasterCharacter->IsAiming();//获取瞄准状态

	FRotator AimRotation = BlasterCharacter->GetBaseAimRotation();//获取基础瞄准旋转
	FRotator MovementRotation = UKismetMathLibrary::MakeRotFromX(BlasterCharacter->GetVelocity());
	FRotator DeltaRot = UKismetMathLibrary::NormalizedDeltaRotator(MovementRotation, AimRotation);
	DeltaRotation = FMath::RInterpTo(DeltaRotation, DeltaRot, DeltaTime, 6.f);
	YawOffset = DeltaRotation.Yaw;

	CharacterRotationLastFrame = CharacterRotation;//上一帧角色旋转
	CharacterRotation = BlasterCharacter->GetActorRotation();//当前帧角色旋转
	const FRotator Delta = UKismetMathLibrary::NormalizedDeltaRotator(CharacterRotation, CharacterRotationLastFrame);//获取差量
	const float Target = Delta.Yaw / DeltaTime;
	const float Interp = FMath::FInterpTo(Lean, Target, DeltaTime, 6.f);//插值
	Lean = FMath::Clamp(Interp, -90.f, 90.f);//限制区间
}
