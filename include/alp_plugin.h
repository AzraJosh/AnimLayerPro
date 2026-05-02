#pragma once

//
// AnimLayerPro Plugin Macros
// Adapted from PoseLayerPro/include/plp_plugin.h (which adapted from DazScriptServer)
//

#ifdef __APPLE__
#define CPP_PLUGIN_DEFINITION DZ_PLUGIN_DEFINITION
#else
#define CPP_PLUGIN_DEFINITION( pluginName ) \
BOOL WINAPI DllMain( HINSTANCE hinstDLL, ULONG fdwReason, LPVOID lpvReserved ) \
{ \
	switch( fdwReason ) { \
	case DLL_PROCESS_ATTACH: break; \
	case DLL_THREAD_ATTACH:  break; \
	case DLL_THREAD_DETACH:  break; \
	case DLL_PROCESS_DETACH: break; \
	} \
	return TRUE; \
} \
\
static DzPlugin s_pluginDef( pluginName ); \
extern "C" __declspec(dllexport) DzVersion getSDKVersion() { return DZ_SDK_VERSION; } \
extern "C" __declspec(dllexport) DzPlugin *getPluginDefinition() { return &s_pluginDef; }
#endif
