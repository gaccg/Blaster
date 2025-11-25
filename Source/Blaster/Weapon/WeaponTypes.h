#pragma once

UENUM(BlueprintType)
enum class EWeaponTypes : uint8
{
	EWT_AssaultRifle UMETA(DisplayName = "Assault Rifle"),

	EWT_RocketLauncer UMETA(DisplayName = "Rocket Launcer"),

	EWT_MAX UMETA(DisplayName = "DefaultMax")
};