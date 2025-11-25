// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Projectile.generated.h"

UCLASS()
class BLASTER_API AProjectile : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AProjectile();
	virtual void Tick(float DeltaTime) override;
	virtual void Destroyed() override;//服务器调用此函数时会自动同步到客户端，因此可以在此函数内执行播放特效，而不是用多播rpc
	
protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere)
	float Damage = 20.f;//默认伤害

	UPROPERTY(EditAnywhere)
	UParticleSystem* ImpactParticles;//粒子变量，用来存储子弹命中时的粒子特效

	UPROPERTY(EditAnywhere)
	class USoundCue* ImpactSound;//声音变量，用来存储子弹命中时的音效

	UPROPERTY(EditAnywhere)
	class UBoxComponent* CollisionBox;

	UFUNCTION()
	virtual void OnHit(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);
private:

	

	UPROPERTY(VisibleAnywhere)
	class UProjectileMovementComponent* ProjectileMovementComponent;//创建一个抛射物运动组件的变量

	UPROPERTY(EditAnywhere)
	class UParticleSystem* Tracer;//粒子系统，用来模拟子弹飞行轨迹

	UPROPERTY()
	class UParticleSystemComponent* TracerComponent;


	

public:	
	
	

};
