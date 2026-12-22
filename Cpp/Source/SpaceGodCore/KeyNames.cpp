// US-T1188: the keys Core's words name (KeyNames.h).

#include "KeyNames.h"

namespace SpaceGod::Core
{
	namespace
	{
		KeyNames::Reader live = nullptr;
	}

	void KeyNames::SetReader(Reader reader) { live = reader; }

	cs::String KeyNames::Of(const char* action, const char* byDefault)
	{
		cs::String s = live != nullptr ? live(action) : cs::String();
		return s.empty() ? cs::String(byDefault) : s;
	}
}
