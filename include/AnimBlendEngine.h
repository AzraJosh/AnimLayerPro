#pragma once

#include "alp_types.h"
#include "BoneGroups.h"
#include <QtCore/QList>
#include <QtCore/QPointer>

class DzNode;
class DzSkeleton;
class DzBone;
class DzFloatProperty;
class DzERCLink;

class AnimBlendEngine {
public:
	AnimBlendEngine();

	// Figure binding
	bool    init(DzSkeleton* skeleton);
	bool    isFigureValid() const;
	DzSkeleton* getSkeleton() const;
	BoneGroups::Generation getGeneration() const;
	QString getFigureName() const;
	QString getFigureLabel() const;
	int     getBoneCount() const;

	// Layer management
	int     addLayer(const QString& name, BlendMode mode);
	void    removeLayer(int index);
	void    moveLayerUp(int index);
	void    moveLayerDown(int index);
	int     layerCount() const;
	AnimLayer&       layerAt(int index);
	const AnimLayer& layerAt(int index) const;

	// Import base animation from DAZ timeline into a new locked layer
	int     importBaseAnimation();

	// F-curve evaluation
	static double evalCurve(const FCurve& curve, int frame);
	static void   insertKey(FCurve& curve, int frame, double value);

	// Blend engine
	PoseSnapshot evaluateAtFrame(int frame) const;
	PoseSnapshot evaluateExcludingLayer(int frame, int excludeIndex) const;
	int          applyToScene(const PoseSnapshot& blended, bool suppressJCMs);

	// Read the figure's currently-displayed pose directly from DAZ scene state.
	// Used by edit-mode entry as a safety net so the figure doesn't snap to
	// rest pose if no base layer exists.
	PoseSnapshot captureScenePose() const;

	// Bake blended result to DAZ timeline
	void    bakeToDaz(int startFrame, int endFrame);

	// Edit mode (timeline swap)
	bool    isInEditMode() const;
	int     editingLayerIndex() const;
	void    enterEditMode(int layerIndex);
	void    exitEditMode();

	// Clear all keyframes from DAZ timeline (public for post-import cleanup)
	void    clearTimelineKeys();

	// JCM control
	void    setJCMsActive(bool active);
	bool    areJCMsDisabled() const;

	// Frame tracking for scrub detection
	int     lastFrame() const;
	void    setLastFrame(int f);

	// Current frame from scene
	int     currentFrame() const;

private:
	// Returns [skeleton, bone0, bone1, ...] — every node we sample/drive for
	// animation. Including the skeleton root captures world-position keys
	// (figure translation/rotation), which are what hold the walk-cycle
	// forward motion + up/down bob, NOT the hip bone.
	QList<DzNode*>   getAnimNodes() const;

	// Channel accessor that works for both bones and the figure root (DzNode
	// exposes the same transform-control methods as DzBone).
	DzFloatProperty* getNodeChannelProp(DzNode* node, const QString& channel) const;

	DzFloatProperty* getBoneChannelProp(DzBone* bone, const QString& channel) const;
	void    cacheJCMLinks();
	void    clearAllTimelineKeys();
	void    writeLayerToTimeline(int layerIndex);
	void    captureTimelineIntoLayer(int layerIndex);

	// QPointer auto-nulls when the skeleton is destroyed (e.g. during app shutdown),
	// so isFigureValid() reliably returns false instead of crashing on a stale pointer.
	QPointer<DzSkeleton>   m_skeleton;
	BoneGroups::Generation m_generation;
	QString                m_figureName;
	QString                m_figureLabel;
	PoseSnapshot           m_restPose;
	QMap<QString, BoneGroups::Group> m_boneToGroup;
	QStringList            m_boneNames;

	QList<AnimLayer>       m_layers;
	int                    m_nextId;

	// Edit mode
	int                    m_editingLayerIndex;

	// Dirty tracking
	PoseSnapshot           m_lastApplied;
	int                    m_lastFrame;

	// JCM cache
	QList<DzERCLink*>      m_jcmLinks;
	bool                   m_jcmsCached;
	bool                   m_jcmsDisabled;
};
