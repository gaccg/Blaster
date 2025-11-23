#pragma once

UENUM(BlueprintType)
enum class ECombatState : uint8
{
	ECS_Unoccupied UMETA(DisplayName = "Unoccupied"),//unoccupied未占用的意思

	ECS_Reloading UMETA(DisplayName = "Reloading"),

	 ECS_MAX UMETA(DisplayName = "DefaultMax")


};
