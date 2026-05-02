#include <dzplugin.h>
#include <dzapp.h>
#include <dzaction.h>

#include "alp_version.h"
#include "alp_plugin.h"
#include "AnimLayerPane.h"

class AnimLayerPaneAction : public DzPaneAction {
	Q_OBJECT
public:
	AnimLayerPaneAction() : DzPaneAction("AnimLayerPane") {}
};

#include "pluginmain.moc"

CPP_PLUGIN_DEFINITION("Anim Layer Pro")

DZ_PLUGIN_AUTHOR("Josh Rother");

DZ_PLUGIN_VERSION(ALP_MAJOR, ALP_MINOR, ALP_REV, ALP_BUILD);

DZ_PLUGIN_DESCRIPTION(QString(
	"Timeline-aware animation layers — Photoshop-style stack with "
	"native DAZ-timeline editing per layer. Version " ALP_VERSION_STR
));

// GUIDs are unique to AnimLayerPro — distinct from PoseLayerPro and Director
DZ_PLUGIN_CLASS_GUID(AnimLayerPane,       f1e2d3c4-b5a6-4789-abcd-ef1234567890);
DZ_PLUGIN_CLASS_GUID(AnimLayerPaneAction, f2e3d4c5-b6a7-4890-bcde-f12345678901);
