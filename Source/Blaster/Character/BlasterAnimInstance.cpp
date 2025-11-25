// Fill out your copyright notice in the Description page of Project Settings.


#include "BlasterAnimInstance.h"
#include "BlasterCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/KismetMathLibrary.h"
#include "Blaster/Weapon/Weapon.h"
#include "Blaster/BlasterTypes/CombatState.h"
void UBlasterAnimInstance::NativeInitializeAnimation()//beginplay
{
	Super::NativeInitializeAnimation();

	BlasterCharacter = Cast<ABlasterCharacter>(TryGetPawnOwner());//将拥有此动画实例的Pawn转换为ABlasterCharacter类型，并赋值给BlasterCharacter指针，即绑定角色与动画实例
}

void UBlasterAnimInstance::NativeUpdateAnimation(float DeltaTime)//tick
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
	bWeaponEquipped = BlasterCharacter->IsWeaponEquipped();//判断角色是否装备了武器
	EquippedWeapon = BlasterCharacter->GetEquippedWeapon();//获取角色装备的武器信息
	bIsCrouched = BlasterCharacter->bIsCrouched;//获取下蹲状态
	bAiming = BlasterCharacter->IsAiming();//获取瞄准状态
	TurningInPlace = BlasterCharacter->GetTurningInPlace();//获取角色转身状态
	bRotateRootBone = BlasterCharacter->ShouldRotateRootBone();//获取是否旋转角色根骨骼
	bElimmed = BlasterCharacter->IsElimmed();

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

	AO_Yaw = BlasterCharacter->GetAO_Yaw();
	AO_Pitch = BlasterCharacter->GetAO_Pitch();

	if (bWeaponEquipped && EquippedWeapon && EquippedWeapon->GetWeaponMesh() && BlasterCharacter->GetMesh())//只有装备了武器，武器不为空，武器网格不为空，角色网格不为空，才可以为角色的左手设置fk，让角色的左手放置到正确的位置
	{
		LeftHandTransform = EquippedWeapon->GetWeaponMesh()->GetSocketTransform(FName("LeftHandSocket"), ERelativeTransformSpace::RTS_World);//获取武器网格上左手插槽的位置，赋值到变量
		FVector OutPosotion;
		FRotator OutRotation;
		BlasterCharacter->GetMesh()->TransformToBoneSpace(FName("hand_r"), LeftHandTransform.GetLocation(), FRotator::ZeroRotator, OutPosotion, OutRotation);//将世界空间转换成相对于右手骨骼的骨骼空间
		LeftHandTransform.SetLocation(OutPosotion);//设置位置
		LeftHandTransform.SetRotation(FQuat(OutRotation));//设置旋转

		if (BlasterCharacter->IsLocallyControlled())
		{
			bLocallyControlled = true;
			FTransform  RightHandTransform = EquippedWeapon->GetWeaponMesh()->GetSocketTransform(FName("hand_r"), ERelativeTransformSpace::RTS_World);
			FRotator LookAtRotation = UKismetMathLibrary::FindLookAtRotation(RightHandTransform.GetLocation(), RightHandTransform.GetLocation() + (RightHandTransform.GetLocation() - BlasterCharacter->GetHitTarget()));

			RightHandRotation = FMath::RInterpTo(RightHandRotation, LookAtRotation, DeltaTime, 30.f);
		}
	}
	bUseFABRIK = BlasterCharacter->GetCombatState() != ECombatState::ECS_Reloading;
	bUseAimOffsets = BlasterCharacter->GetCombatState() != ECombatState::ECS_Reloading && !BlasterCharacter->GetDisableGameplay();
	bTransformRightHand = BlasterCharacter->GetCombatState() != ECombatState::ECS_Reloading && !BlasterCharacter->GetDisableGameplay();
}
