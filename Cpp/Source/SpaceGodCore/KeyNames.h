#pragma once

// US-T1188: the keys Core's own words name (the role panels). Core reads no keys, so the app gives the reader of the live
// bindings (Input/KeyBindings.cpp, Declare); without one (the headless Bench) the default key is named.

#include "Cs/Cs.h"

namespace SpaceGod::Core
{
	class SPACEGODCORE_API KeyNames final
	{
	public:
		/// <summary>The bindings of an action (its key in the action map, "rollLeft") as a hint prints them.</summary>
		using Reader = cs::String (*)(const char* action);
		static void SetReader(Reader reader);

		static cs::String Of(const char* action, const char* byDefault);
	};
}
