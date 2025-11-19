// Fill out your copyright notice in the Description page of Project Settings.


#include "ProjectileWeapon.h"
#include "Engine/SkeletalMeshSocket.h"
#include "Projectile.h"
void AProjectileWeapon::Fire(const FVector& HitTarget)
{
	Super::Fire(HitTarget);

	if (!HasAuthority()) return;
	APawn* InstigatorPawn = Cast<APawn>(GetOwner());//将武器拥有者设置为发起者
	const USkeletalMeshSocket* MuzzleFlashSocket = GetWeaponMesh()->GetSocketByName(FName("MuzzleFlash"));//获取武器枪口插槽
	if (MuzzleFlashSocket)
	{
		FTransform SocketTransform = MuzzleFlashSocket->GetSocketTransform(GetWeaponMesh());//获取插槽变换矩阵
		FVector ToTarget = HitTarget - SocketTransform.GetLocation();//获取枪口指向目标的向量
		FRotator TargetRotation = ToTarget.Rotation();

		if (ProjectileClass && InstigatorPawn)
		{
			//设置生成物体的参数
			FActorSpawnParameters SpawnParams;//创建 Actor 生成参数结构体（FActorSpawnParameters），用于配置抛射物生成时的附加属性（拥有者、发起者、生成碰撞处理等）。
			SpawnParams.Owner = GetOwner();//设置抛射物的Owner（拥有者）为当前武器的拥有者（即持有武器的角色）
			SpawnParams.Instigator = InstigatorPawn;//设置抛射物的Instigator（发起者）为持有武器的APawn；

			UWorld* World = GetWorld();//UWorld是 UE 中管理 Actor 生成、关卡逻辑、时间的核心对象，所有SpawnActor操作必须通过UWorld执行。
			if (World)
			{
				World->SpawnActor < AProjectile > (
					ProjectileClass,//指定要生成的抛射物类（蓝图可配置的TSubclassOf<AProjectile>）
					SocketTransform.GetLocation(),//抛射物的生成位置（枪口插槽的世界位置）
					TargetRotation,//抛射物的生成旋转（指向目标的方向）
					SpawnParams//生成参数（包含拥有者、发起者等配置）
					);
			}
		}
	}
}
