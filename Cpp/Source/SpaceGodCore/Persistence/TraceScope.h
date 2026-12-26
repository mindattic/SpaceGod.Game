#pragma once
// A named scope in an Unreal Insights trace (-trace=cpu), for Core code, which must not include Unreal headers: the
// module shell (Module/SpaceGodCoreModule.cpp) implements it. Nothing in the standalone build.

namespace SpaceGod::Core
{
#ifdef SPACEGOD_STANDALONE
	struct TraceScope
	{
		explicit TraceScope(const char*) {}
		~TraceScope() {} // not trivial, so a scope is never "unused"
	};
#else
	struct SPACEGODCORE_API TraceScope
	{
		explicit TraceScope(const char* name);
		~TraceScope();
		TraceScope(const TraceScope&) = delete;
		TraceScope& operator=(const TraceScope&) = delete;
	};
#endif
}
