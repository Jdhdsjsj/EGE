// EGE Bodycam - diegetik ekran damgası.

#include "UI/EGEBodycamOverlayWidget.h"

#include "Camera/EGEBodycamSettings.h"
#include "Mission/EGEMissionSubsystem.h"
#include "Weapons/EGEWeaponComponent.h"
#include "Weapons/EGEWeaponSettings.h"

#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Misc/DateTime.h"
#include "Styling/CoreStyle.h"

namespace
{
	// Dolu daire (U+25CF). Kaynak dosya ASCII kalsın diye kaçış dizisiyle yazılır.
	const TCHAR* const RecDotGlyph = TEXT("\u25CF");

	const FName MonoTypeface(TEXT("Mono"));

	// Metnin her zeminde okunması için ince gölge.
	const FVector2D ShadowOffset(1.0, 1.0);
	const FLinearColor ShadowColor(0.0f, 0.0f, 0.0f, 0.75f);

	// Satır içi öğeler arasındaki boşluk (piksel).
	constexpr float InlineSpacing = 10.0f;
	constexpr float LineSpacing = 2.0f;

	constexpr int32 MinutesPerHour = 60;
	constexpr float SecondsPerMinute = 60.0f;
	constexpr float FullPercent = 100.0f;

	const FAnchors TopRightAnchor(1.0f, 0.0f, 1.0f, 0.0f);
	const FVector2D TopRightAlignment(1.0, 0.0);

	const FAnchors BottomCenterAnchor(0.5f, 1.0f, 0.5f, 1.0f);
	const FVector2D BottomCenterAlignment(0.5, 1.0);

	// Geçici satırın ekranın alt kenarından uzaklığı, damga kenar boşluğunun katı olarak.
	constexpr float StatusLineMarginScale = 3.0f;

	const TCHAR* GetMagazineEstimateText(const EEGEMagazineEstimate Estimate)
	{
		switch (Estimate)
		{
		case EEGEMagazineEstimate::Empty:
			return TEXT("MAG: EMPTY");
		case EEGEMagazineEstimate::NearlyEmpty:
			return TEXT("MAG: NEARLY EMPTY");
		case EEGEMagazineEstimate::Low:
			return TEXT("MAG: LOW");
		case EEGEMagazineEstimate::Half:
			return TEXT("MAG: ABOUT HALF");
		case EEGEMagazineEstimate::NearlyFull:
			return TEXT("MAG: NEARLY FULL");
		default:
			return TEXT("MAG: FULL");
		}
	}
}

TSharedRef<SWidget> UEGEBodycamOverlayWidget::RebuildWidget()
{
	if (WidgetTree != nullptr && WidgetTree->RootWidget == nullptr)
	{
		BuildWidgetTree();
	}

	return Super::RebuildWidget();
}

UTextBlock* UEGEBodycamOverlayWidget::CreateLine(const FName Name, const FLinearColor& Color) const
{
	const UEGEBodycamSettings* Settings = GetDefault<UEGEBodycamSettings>();

	UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), Name);
	Text->SetFont(FCoreStyle::GetDefaultFontStyle(MonoTypeface, Settings->OverlayFontSize));
	Text->SetColorAndOpacity(FSlateColor(Color));
	Text->SetShadowOffset(ShadowOffset);
	Text->SetShadowColorAndOpacity(ShadowColor);
	return Text;
}

void UEGEBodycamOverlayWidget::BuildWidgetTree()
{
	const UEGEBodycamSettings* Settings = GetDefault<UEGEBodycamSettings>();

	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("Root"));
	WidgetTree->RootWidget = Root;

	UVerticalBox* Stack = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Stack"));
	UCanvasPanelSlot* StackSlot = Root->AddChildToCanvas(Stack);
	StackSlot->SetAnchors(TopRightAnchor);
	StackSlot->SetAlignment(TopRightAlignment);
	StackSlot->SetPosition(FVector2D(-Settings->OverlayMargin, Settings->OverlayMargin));
	StackSlot->SetAutoSize(true);

	// 1. satır: yanıp sönen kayıt ışığı, REC yazısı, pil
	UHorizontalBox* StatusRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("StatusRow"));

	RecDotText = CreateLine(TEXT("RecDot"), Settings->RecColor);
	RecDotText->SetText(FText::FromString(RecDotGlyph));
	StatusRow->AddChildToHorizontalBox(RecDotText);

	UTextBlock* RecLabel = CreateLine(TEXT("RecLabel"), Settings->RecColor);
	RecLabel->SetText(FText::FromString(TEXT("REC")));
	StatusRow->AddChildToHorizontalBox(RecLabel)->SetPadding(FMargin(InlineSpacing * 0.5f, 0.0f, InlineSpacing * 2.0f, 0.0f));

	BatteryText = CreateLine(TEXT("Battery"), Settings->OverlayTextColor);
	StatusRow->AddChildToHorizontalBox(BatteryText);

	UVerticalBoxSlot* StatusSlot = Stack->AddChildToVerticalBox(StatusRow);
	StatusSlot->SetHorizontalAlignment(HAlign_Right);
	StatusSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, LineSpacing));

	// 2. satır: tarih, saat ve UTC farkı
	TimestampText = CreateLine(TEXT("Timestamp"), Settings->OverlayTextColor);
	UVerticalBoxSlot* TimestampSlot = Stack->AddChildToVerticalBox(TimestampText);
	TimestampSlot->SetHorizontalAlignment(HAlign_Right);
	TimestampSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, LineSpacing));

	// 3. ve 4. satır: birim ve kamera kimliği (sabit metin)
	UTextBlock* UnitText = CreateLine(TEXT("Unit"), Settings->OverlayTextColor);
	UnitText->SetText(FText::FromString(FString::Printf(TEXT("UNIT: %s"), *Settings->UnitId)));
	UVerticalBoxSlot* UnitSlot = Stack->AddChildToVerticalBox(UnitText);
	UnitSlot->SetHorizontalAlignment(HAlign_Right);
	UnitSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, LineSpacing));

	UTextBlock* CameraText = CreateLine(TEXT("CameraId"), Settings->OverlayTextColor);
	CameraText->SetText(FText::FromString(Settings->CameraId));
	Stack->AddChildToVerticalBox(CameraText)->SetHorizontalAlignment(HAlign_Right);

	// Geçici satır: telsiz altyazısı ya da şarjör kontrolünün sonucu.
	StatusText = CreateLine(TEXT("Status"), Settings->OverlayTextColor);
	StatusText->SetVisibility(ESlateVisibility::Collapsed);
	UCanvasPanelSlot* StatusLineSlot = Root->AddChildToCanvas(StatusText);
	StatusLineSlot->SetAnchors(BottomCenterAnchor);
	StatusLineSlot->SetAlignment(BottomCenterAlignment);
	StatusLineSlot->SetPosition(FVector2D(0.0, -Settings->OverlayMargin * StatusLineMarginScale));
	StatusLineSlot->SetAutoSize(true);
}

void UEGEBodycamOverlayWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// Damga fare ve dokunma girdisini asla yakalamaz.
	SetVisibility(ESlateVisibility::HitTestInvisible);

	ElapsedSeconds = 0.0f;
	LastShownSecond = INDEX_NONE;
	LastShownBattery = INDEX_NONE;
	RefreshTimestamp();
	RefreshBattery();
}

void UEGEBodycamOverlayWidget::NativeTick(const FGeometry& MyGeometry, const float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	ElapsedSeconds += InDeltaTime;

	const UEGEBodycamSettings* Settings = GetDefault<UEGEBodycamSettings>();
	if (RecDotText != nullptr)
	{
		const float Phase = FMath::Fmod(ElapsedSeconds, Settings->RecBlinkPeriod) / Settings->RecBlinkPeriod;
		RecDotText->SetRenderOpacity(Phase < Settings->RecBlinkDuty ? 1.0f : 0.0f);
	}

	RefreshTimestamp();
	RefreshBattery();
	RefreshStatusLine();
}

bool UEGEBodycamOverlayWidget::GetMagazineCheckLine(FString& OutText)
{
	const UEGEWeaponSettings* Settings = GetDefault<UEGEWeaponSettings>();
	const APawn* Pawn = GetOwningPlayerPawn();
	const UEGEWeaponComponent* Weapon = Pawn != nullptr ? Pawn->FindComponentByClass<UEGEWeaponComponent>() : nullptr;
	const UWorld* World = GetWorld();

	const double CheckTime = Weapon != nullptr ? Weapon->GetLastMagazineCheckTime() : -1.0;
	if (!Settings->bShowMagazineCheckText || World == nullptr || CheckTime < 0.0
		|| World->GetTimeSeconds() - CheckTime >= Settings->MagazineCheckTextDuration)
	{
		return false;
	}

	OutText = GetMagazineEstimateText(Weapon->GetLastMagazineEstimate());
	return true;
}

void UEGEBodycamOverlayWidget::RefreshStatusLine()
{
	if (StatusText == nullptr)
	{
		return;
	}

	// Telsiz altyazısı önceliklidir; yoksa şarjör kontrolünün sonucu gösterilir.
	FString Line;
	const UWorld* World = GetWorld();
	const UEGEMissionSubsystem* Mission = World != nullptr ? World->GetSubsystem<UEGEMissionSubsystem>() : nullptr;
	const bool bShow = (Mission != nullptr && Mission->GetCaption(Line)) || GetMagazineCheckLine(Line);

	if (!bShow)
	{
		StatusText->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	if (!Line.Equals(ShownStatus))
	{
		ShownStatus = Line;
		StatusText->SetText(FText::FromString(Line));
	}
	StatusText->SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UEGEBodycamOverlayWidget::RefreshTimestamp()
{
	if (TimestampText == nullptr)
	{
		return;
	}

	const FDateTime Now = FDateTime::Now();
	if (Now.GetSecond() == LastShownSecond)
	{
		return;
	}
	LastShownSecond = Now.GetSecond();

	const UEGEBodycamSettings* Settings = GetDefault<UEGEBodycamSettings>();
	int32 OffsetMinutes = Settings->UtcOffsetMinutes;
	if (Settings->bUseSystemUtcOffset)
	{
		OffsetMinutes = FMath::RoundToInt32((Now - FDateTime::UtcNow()).GetTotalMinutes());
	}

	const TCHAR Sign = OffsetMinutes < 0 ? TEXT('-') : TEXT('+');
	const int32 AbsoluteMinutes = FMath::Abs(OffsetMinutes);

	const FString Stamp = FString::Printf(TEXT("%04d-%02d-%02d %02d:%02d:%02d %c%02d%02d"),
		Now.GetYear(), Now.GetMonth(), Now.GetDay(),
		Now.GetHour(), Now.GetMinute(), Now.GetSecond(),
		Sign, AbsoluteMinutes / MinutesPerHour, AbsoluteMinutes % MinutesPerHour);

	TimestampText->SetText(FText::FromString(Stamp));
}

void UEGEBodycamOverlayWidget::RefreshBattery()
{
	if (BatteryText == nullptr)
	{
		return;
	}

	const UEGEBodycamSettings* Settings = GetDefault<UEGEBodycamSettings>();
	const float DrainedPercent = ElapsedSeconds / (Settings->BatteryLifeMinutes * SecondsPerMinute) * FullPercent;
	const int32 Percent = FMath::Clamp(FMath::RoundToInt32(Settings->BatteryStartPercent - DrainedPercent), 0, 100);
	if (Percent == LastShownBattery)
	{
		return;
	}
	LastShownBattery = Percent;

	BatteryText->SetText(FText::FromString(FString::Printf(TEXT("BAT %d%%"), Percent)));
}
