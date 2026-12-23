// EGE Bodycam - insan figürü (manken) ayarları.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "EGECharacterVisualSettings.generated.h"

/**
 * Düşmanların ve rehinenin gövdesi için kullanılan iskeletli mesh ve animasyonlar.
 *
 * Varsayılan yollar, motorla birlikte gelen manken paketini gösterir (Templates/TemplateResources/High/Characters).
 * Paket depoya konmaz: Tools/Bootstrap.ps1 onu kurulu motordan Content/Characters/Mannequins altına kopyalar.
 * Dosyalar yoksa karakterler yer tutucu şekilleriyle (silindir) çalışmayı sürdürür.
 *
 * Editörde: Project Settings > Game > EGE Characters.
 * Diskte:   Config/DefaultGame.ini -> [/Script/EGEBodycam.EGECharacterVisualSettings]
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "EGE Characters"))
class EGEBODYCAM_API UEGECharacterVisualSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Mesh", meta = (AllowedClasses = "/Script/Engine.SkeletalMesh"))
	FSoftObjectPath BodyMesh = FSoftObjectPath(TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"));

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Mesh", meta = (AllowedClasses = "/Script/Engine.SkeletalMesh"))
	FSoftObjectPath AlternateBodyMesh = FSoftObjectPath(TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple.SKM_Quinn_Simple"));

	/** Mesh'in kapsül tabanına göre dönüşü (derece): manken +Y'ye bakacak şekilde modellenmiştir. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Mesh")
	float MeshYaw = -90.0f;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Animation|Armed", meta = (AllowedClasses = "/Script/Engine.AnimSequenceBase"))
	FSoftObjectPath ArmedIdle = FSoftObjectPath(TEXT("/Game/Characters/Mannequins/Anims/Rifle/MF_Rifle_Idle_ADS.MF_Rifle_Idle_ADS"));

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Animation|Armed", meta = (AllowedClasses = "/Script/Engine.AnimSequenceBase"))
	FSoftObjectPath ArmedWalk = FSoftObjectPath(TEXT("/Game/Characters/Mannequins/Anims/Rifle/Walk/MF_Rifle_Walk_Fwd.MF_Rifle_Walk_Fwd"));

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Animation|Armed", meta = (AllowedClasses = "/Script/Engine.AnimSequenceBase"))
	FSoftObjectPath ArmedJog = FSoftObjectPath(TEXT("/Game/Characters/Mannequins/Anims/Rifle/Jog/MF_Rifle_Jog_Fwd.MF_Rifle_Jog_Fwd"));

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Animation|Unarmed", meta = (AllowedClasses = "/Script/Engine.AnimSequenceBase"))
	FSoftObjectPath UnarmedIdle = FSoftObjectPath(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle.MM_Idle"));

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Animation|Unarmed", meta = (AllowedClasses = "/Script/Engine.AnimSequenceBase"))
	FSoftObjectPath UnarmedWalk = FSoftObjectPath(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Walk/MF_Unarmed_Walk_Fwd.MF_Unarmed_Walk_Fwd"));

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Animation|Unarmed", meta = (AllowedClasses = "/Script/Engine.AnimSequenceBase"))
	FSoftObjectPath UnarmedJog = FSoftObjectPath(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Jog/MF_Unarmed_Jog_Fwd.MF_Unarmed_Jog_Fwd"));

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Animation", meta = (AllowedClasses = "/Script/Engine.AnimSequenceBase"))
	FSoftObjectPath Death = FSoftObjectPath(TEXT("/Game/Characters/Mannequins/Anims/Death/MM_Death_Front_01.MM_Death_Front_01"));

	/** Manken materyalindeki boya rengi parametresinin adı. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Mesh")
	FName PaintParameter = TEXT("Paint Tint");

	/** Düşman kıyafet renkleri (doğrusal RGB); her düşman adına göre birini alır. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Mesh")
	TArray<FLinearColor> EnemyPaints = {
		FLinearColor(0.020f, 0.020f, 0.025f),
		FLinearColor(0.050f, 0.060f, 0.030f),
		FLinearColor(0.020f, 0.030f, 0.070f),
		FLinearColor(0.080f, 0.050f, 0.030f),
		FLinearColor(0.100f, 0.100f, 0.100f)
	};

	/** Bu hızın (cm/sn) altında duruş, üstünde yürüyüş animasyonu oynar. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Animation", meta = (ClampMin = "0.0", Units = "cm/s"))
	float WalkSpeedThreshold = 20.0f;

	/** Bu hızın (cm/sn) üstünde koşu animasyonu oynar. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Animation", meta = (ClampMin = "0.0", Units = "cm/s"))
	float JogSpeedThreshold = 300.0f;

	/** Yer tutucu silahın bağlandığı kemik ve o kemiğe göre konumu / dönüşü. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	FName WeaponBone = TEXT("hand_r");

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	FVector WeaponHandOffset = FVector(14.0, 0.0, 0.0);

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	FRotator WeaponHandRotation = FRotator::ZeroRotator;

	/** Elde tutulan yer tutucu silahın ölçüleri (cm): uzunluk, kalınlık, yükseklik. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	FVector HeldWeaponSize = FVector(72.0, 5.0, 12.0);
};
