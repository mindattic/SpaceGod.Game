#pragma once
// US-T1248: the language the interface is shown in. Data/Languages/<code>.json holds one language: its name and its texts,
// English to translated (Core's LanguageTable says how they are matched). Every label goes through GUI's one text path, which
// asks Of. The setting is Settings > Interface > Language.

#include "Cs/Cs.h"

namespace SpaceGod::UI
{
	class Language
	{
	public:
		/// The languages the game ships, English first, as the setting lists them.
		static cs::List<cs::String> Names();
		/// Shows the interface in the language at this place in Names. A scripted run stays in English, so its shots are alike.
		static void Use(int index);
		/// The text as the player reads it.
		static const cs::String& Of(const cs::String& english);
	};
}
