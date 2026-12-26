// The UE module shell around SpaceGodCore. This is the only SpaceGodCore file allowed Unreal headers; the
// Core itself is plain C++20 (see docs/MIGRATION.md) and has no startup work, so the default module will do.

#include "Modules/ModuleManager.h"
#include "Persistence/TraceScope.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"

namespace SpaceGod::Core
{
	TraceScope::TraceScope(const char* name)
	{
#if CPUPROFILERTRACE_ENABLED
		FCpuProfilerTrace::OutputBeginDynamicEvent(name);
#endif
	}

	TraceScope::~TraceScope()
	{
#if CPUPROFILERTRACE_ENABLED
		FCpuProfilerTrace::OutputEndEvent();
#endif
	}
}

IMPLEMENT_MODULE(FDefaultModuleImpl, SpaceGodCore);
