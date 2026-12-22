// US-T993: the loading screen (see LoadingScreen.h).
#include "UI/LoadingScreen.h"

#include "UI/Language.h"

#include "Cs/Cs.h"

#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "MoviePlayer.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Images/SThrobber.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace SpaceGod::UI
{
	namespace
	{
		/// Its own thread draws this: it holds no game object and changes nothing.
		TSharedRef<SWidget> Picture()
		{
			const cs::String word = Language::Of("Loading");
			return SNew(SOverlay)
				+ SOverlay::Slot()
				[
					SNew(SImage).Image(FCoreStyle::Get().GetBrush("WhiteBrush")).ColorAndOpacity(FLinearColor(0.001f, 0.0015f, 0.003f, 1.0f))
				]
				+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
					[
						SNew(STextBlock).Text(FText::FromString(TEXT("SPACEGOD"))).Font(FCoreStyle::GetDefaultFontStyle("Bold", 40)).ColorAndOpacity(FLinearColor(0.88f, 0.92f, 1.0f))
					]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.0f, 22.0f, 0.0f, 0.0f)
					[
						SNew(SThrobber).NumPieces(5)
					]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.0f, 14.0f, 0.0f, 0.0f)
					[
						SNew(STextBlock).Text(FText::FromString(UTF8_TO_TCHAR(word.c_str()))).Font(FCoreStyle::GetDefaultFontStyle("Regular", 13)).ColorAndOpacity(FLinearColor(0.45f, 0.55f, 0.68f))
					]
				];
		}

		void Prepare()
		{
			FLoadingScreenAttributes screen;
			screen.bAutoCompleteWhenLoadingCompletes = true;
			screen.bMoviesAreSkippable = false;
			screen.MinimumLoadingScreenDisplayTime = 0.4f; // long enough to be read as a screen and not a flash
			screen.WidgetLoadingScreen = Picture();
			GetMoviePlayer()->SetupLoadingScreen(screen);
		}
	}

	void LoadingScreen::Install()
	{
		if (IsRunningCommandlet() || IsRunningDedicatedServer() || GIsEditor || !FApp::CanEverRender() || FApp::IsUnattended()) return;
		if (FParse::Param(FCommandLine::Get(), TEXT("RenderOffScreen"))) return;
		if (IGameMoviePlayer* player = GetMoviePlayer()) player->OnPrepareLoadingScreen().AddStatic(&Prepare);
	}
}
