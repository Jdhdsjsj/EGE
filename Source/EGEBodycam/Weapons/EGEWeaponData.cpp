// EGE Bodycam - silah verisi.

#include "Weapons/EGEWeaponData.h"

UEGEWeaponData::UEGEWeaponData()
{
	FireModes = { EEGEFireMode::Safe, EEGEFireMode::Semi, EEGEFireMode::Auto };

	// Gövde kamerası göğüstedir: nişan pozunda silah kameranın üstünde ve ortasındadır,
	// alçak hazırda namlu sola ve aşağı bakar.
	LowReadyPose.Location = FVector(30.0, 12.0, -8.0);
	LowReadyPose.Rotation = FRotator(-38.0, -12.0, 8.0);
	LowReadyPose.SwayScale = 1.2f;
	LowReadyPose.RecoilScale = 1.4f;

	HighReadyPose.Location = FVector(36.0, 10.0, 5.0);
	HighReadyPose.Rotation = FRotator(0.0, 0.0, 0.0);
	HighReadyPose.SwayScale = 1.0f;
	HighReadyPose.RecoilScale = 1.2f;

	PointShootingPose.Location = FVector(46.0, 7.0, 9.0);
	PointShootingPose.Rotation = FRotator(0.0, 0.0, 0.0);
	PointShootingPose.SwayScale = 0.85f;
	PointShootingPose.RecoilScale = 1.15f;

	AdsPose.Location = FVector(34.0, 0.0, 19.0);
	AdsPose.Rotation = FRotator(0.0, 0.0, 0.0);
	AdsPose.SwayScale = 0.35f;
	AdsPose.RecoilScale = 0.8f;

	ReloadPose.Location = FVector(30.0, 9.0, 2.0);
	ReloadPose.Rotation = FRotator(22.0, -8.0, -28.0);
	ReloadPose.SwayScale = 1.5f;
	ReloadPose.RecoilScale = 1.0f;

	MagazineCheckPose.Location = FVector(27.0, 5.0, 6.0);
	MagazineCheckPose.Rotation = FRotator(14.0, 6.0, 62.0);
	MagazineCheckPose.SwayScale = 1.2f;
	MagazineCheckPose.RecoilScale = 1.0f;

	LocationSpring.Frequency = 4.2f;
	LocationSpring.DampingRatio = 0.72f;
	RotationSpring.Frequency = 5.5f;
	RotationSpring.DampingRatio = 0.62f;
}
