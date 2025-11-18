// Fill out your copyright notice in the Description page of Project Settings.


#include "OverheadWidget.h"
#include "Components/TextBlock.h"//文本块头文件

void UOverheadWidget::SetDisplayText(FString TextToDisplay)
{
	if (DisplayText)
	{
		DisplayText->SetText(FText::FromString(TextToDisplay));//将参数值设置为文本内容
	}
}

void UOverheadWidget::ShowPlayerNetRole(APawn* InPawn)
{
	ENetRole LocalRole = InPawn->GetLocalRole();//获取角色类型枚举类型并保存到局部变量
	FString  Role;
	switch (LocalRole)//根据角色类型枚举值为Role赋值
	{
	case ENetRole::ROLE_Authority:
		Role = FString("Authority");
		break;
	case ENetRole::ROLE_SimulatedProxy:
		Role = FString("SimulatedProxy");
		break;
	case ENetRole::ROLE_AutonomousProxy:
		Role = FString("AutonmousProxy");
		break;
	case ENetRole::ROLE_None:
		Role = FString("None");
	}
	FString LocalRoleString = FString::Printf(TEXT("Local RoleL: %s"), *Role);
	SetDisplayText(LocalRoleString);
}

void UOverheadWidget::NativeDestruct()
{
	RemoveFromParent();
	Super::NativeDestruct();//销毁、清理类函数先子后父，初始化类函数先父后子
}
