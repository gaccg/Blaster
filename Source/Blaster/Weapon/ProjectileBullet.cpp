// Fill out your copyright notice in the Description page of Project Settings.


#include "ProjectileBullet.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Character.h"
void AProjectileBullet::OnHit(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
	ACharacter* OwnerCharacter = Cast<ACharacter>(GetOwner());//在之前的生成子弹代码中，设置了子弹的owner是武器，在装备的武器函数中设置武器的owner是角色，所以可以将getowner的结果转换成角色
	if (OwnerCharacter)
	{
		AController* OwnerController = OwnerCharacter->Controller;//通过角色获取控制器
		if (OwnerController)
		{
			UGameplayStatics::ApplyDamage(OtherActor, Damage, OwnerController, this, UDamageType::StaticClass());//应用伤害的函数，还要创建一个回调函数用来相应
			//static void ApplyDamage(
			//	AActor * DamageTarget,                  // 受伤害的目标Actor
			//	float BaseDamage,                      // 基础伤害值
			//	AController * EventInstigator,          // 伤害发起者的控制器（如玩家/AI控制器）
			//	AActor * DamageCauser,                  // 实际造成伤害的Actor（如子弹、武器、陷阱）
			//	TSubclassOf<UDamageType> DamageTypeClass // 伤害类型类（区分伤害类型）
			//);
		}
	}
	Super::OnHit(HitComp, OtherActor, OtherComp, NormalImpulse, Hit);// 因为父类的碰撞事件中有销毁子弹的代码，所以最后调用父类
}
