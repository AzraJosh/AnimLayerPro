#include "AnimBlendEngine.h"

#include <dzskeleton.h>
#include <dzbone.h>
#include <dznode.h>
#include <dzobject.h>
#include <dzmodifier.h>
#include <dzmorph.h>
#include <dzfloatproperty.h>
#include <dzproperty.h>
#include <dzerclink.h>
#include <dzscene.h>

#include <QtGui/QApplication>
#include <cmath>

AnimBlendEngine::AnimBlendEngine()
	: m_skeleton(NULL)
	, m_generation(BoneGroups::Unknown)
	, m_nextId(1)
	, m_editingLayerIndex(-1)
	, m_lastFrame(-1)
	, m_jcmsCached(false)
	, m_jcmsDisabled(false)
{
}

// ─── Figure binding ─────────────────────────────────────────────────────────

bool AnimBlendEngine::init(DzSkeleton* skeleton)
{
	if (!skeleton)
		return false;

	m_skeleton = skeleton;
	m_figureName = skeleton->getName();
	m_figureLabel = skeleton->getLabel();
	m_generation = BoneGroups::detectGeneration(skeleton);
	m_boneToGroup = BoneGroups::buildBoneToGroupMap(m_generation);

	// Map the figure root to the Hip group so mask filtering treats root
	// translation/rotation (walk-cycle world motion) the same as the hip.
	m_boneToGroup.insert(m_figureName, BoneGroups::Hip);

	// Capture rest pose for every animatable node — figure root + bones.
	// Including the figure root captures world-position rest defaults so
	// walk-cycle root motion (forward/up-down) is part of the layered model.
	m_boneNames.clear();
	m_restPose.clear();

	// Cache the bone list temporarily (init runs before m_skeleton is fully
	// available to the helper — but we just set m_skeleton above, so use it).
	QList<DzNode*> nodes = getAnimNodes();
	for (int i = 0; i < nodes.size(); i++) {
		DzNode* node = nodes[i];
		if (!node) continue;

		QString name = node->getName();
		m_boneNames.append(name);

		BoneSnapshot snap;
		DzFloatProperty* p;
		p = node->getXRotControl();   if (p) snap.xRot = p->getDefaultValue();
		p = node->getYRotControl();   if (p) snap.yRot = p->getDefaultValue();
		p = node->getZRotControl();   if (p) snap.zRot = p->getDefaultValue();
		p = node->getXPosControl();   if (p) snap.xPos = p->getDefaultValue();
		p = node->getYPosControl();   if (p) snap.yPos = p->getDefaultValue();
		p = node->getZPosControl();   if (p) snap.zPos = p->getDefaultValue();
		p = node->getXScaleControl(); if (p) snap.xScale = p->getDefaultValue();
		p = node->getYScaleControl(); if (p) snap.yScale = p->getDefaultValue();
		p = node->getZScaleControl(); if (p) snap.zScale = p->getDefaultValue();
		p = node->getScaleControl();  if (p) snap.scale = p->getDefaultValue();

		m_restPose.insert(name, snap);
	}

	m_layers.clear();
	m_nextId = 1;
	m_editingLayerIndex = -1;
	m_lastApplied.clear();
	m_lastFrame = -1;
	m_jcmsCached = false;
	m_jcmLinks.clear();
	m_jcmsDisabled = false;

	return true;
}

bool AnimBlendEngine::isFigureValid() const { return m_skeleton != NULL; }
DzSkeleton* AnimBlendEngine::getSkeleton() const { return m_skeleton; }
BoneGroups::Generation AnimBlendEngine::getGeneration() const { return m_generation; }
QString AnimBlendEngine::getFigureName() const { return m_figureName; }
QString AnimBlendEngine::getFigureLabel() const { return m_figureLabel; }
int AnimBlendEngine::getBoneCount() const { return m_boneNames.size(); }

// ─── Layer management ───────────────────────────────────────────────────────

int AnimBlendEngine::addLayer(const QString& name, BlendMode mode)
{
	AnimLayer layer;
	layer.id = m_nextId++;
	layer.name = name;
	layer.mode = mode;
	layer.weight = 1.0f;
	layer.muted = false;
	layer.solo = false;
	layer.locked = false;
	layer.maskGroups = BoneGroups::defaultMask();

	m_layers.append(layer);
	return m_layers.size() - 1;
}

void AnimBlendEngine::removeLayer(int index)
{
	if (index >= 0 && index < m_layers.size()) {
		if (m_editingLayerIndex == index)
			exitEditMode();
		else if (m_editingLayerIndex > index)
			m_editingLayerIndex--;
		m_layers.removeAt(index);
	}
}

void AnimBlendEngine::moveLayerUp(int index)
{
	if (index >= 0 && index < m_layers.size() - 1) {
		m_layers.swap(index, index + 1);
		if (m_editingLayerIndex == index)
			m_editingLayerIndex = index + 1;
		else if (m_editingLayerIndex == index + 1)
			m_editingLayerIndex = index;
	}
}

void AnimBlendEngine::moveLayerDown(int index)
{
	if (index > 0 && index < m_layers.size()) {
		m_layers.swap(index, index - 1);
		if (m_editingLayerIndex == index)
			m_editingLayerIndex = index - 1;
		else if (m_editingLayerIndex == index - 1)
			m_editingLayerIndex = index;
	}
}

int AnimBlendEngine::layerCount() const { return m_layers.size(); }
AnimLayer& AnimBlendEngine::layerAt(int index) { return m_layers[index]; }
const AnimLayer& AnimBlendEngine::layerAt(int index) const { return m_layers[index]; }

// ─── Channel property + animatable-node helpers ────────────────────────────

QList<DzNode*> AnimBlendEngine::getAnimNodes() const
{
	QList<DzNode*> result;
	if (!m_skeleton) return result;
	// Figure root first — holds the world-position keys (forward motion + bob
	// for a walk cycle), which the hip bone does NOT carry.
	result.append(m_skeleton);
	QObjectList bones = m_skeleton->getAllBones();
	for (int i = 0; i < bones.size(); i++) {
		DzBone* b = qobject_cast<DzBone*>(bones[i]);
		if (b) result.append(b);
	}
	return result;
}

DzFloatProperty* AnimBlendEngine::getNodeChannelProp(DzNode* node, const QString& ch) const
{
	if (!node) return NULL;
	if (ch == "xRot")   return node->getXRotControl();
	if (ch == "yRot")   return node->getYRotControl();
	if (ch == "zRot")   return node->getZRotControl();
	if (ch == "xPos")   return node->getXPosControl();
	if (ch == "yPos")   return node->getYPosControl();
	if (ch == "zPos")   return node->getZPosControl();
	if (ch == "xScale") return node->getXScaleControl();
	if (ch == "yScale") return node->getYScaleControl();
	if (ch == "zScale") return node->getZScaleControl();
	if (ch == "scale")  return node->getScaleControl();
	return NULL;
}

DzFloatProperty* AnimBlendEngine::getBoneChannelProp(DzBone* bone, const QString& ch) const
{
	return getNodeChannelProp(bone, ch);
}

// ─── Import base animation ──────────────────────────────────────────────────

int AnimBlendEngine::importBaseAnimation()
{
	if (!m_skeleton) return -1;

	int idx = addLayer("Base Animation", Additive);
	AnimLayer& layer = m_layers[idx];
	layer.locked = true;

	DzTime fps = dzScene->getTimeStep();
	QList<DzNode*> nodes = getAnimNodes();
	int totalKeys = 0;

	for (int i = 0; i < nodes.size(); i++) {
		DzNode* node = nodes[i];
		if (!node) continue;

		QString name = node->getName();
		for (int c = 0; c < ALP_NUM_CHANNELS; c++) {
			QString ch = QString::fromLatin1(ALP_CHANNELS[c]);
			DzFloatProperty* prop = getNodeChannelProp(node, ch);
			if (!prop) continue;

			int numKeys = prop->getNumKeys();
			if (numKeys == 0) continue;

			FCurve curve;
			for (int k = 0; k < numKeys; k++) {
				DzTime keyTime = prop->getKeyTime(k);
				double keyVal = prop->getKeyValue(k);
				int frame = (int)((double)keyTime / (double)fps + 0.5);
				curve.append(BoneKeyframe(frame, keyVal));
			}
			layer.curves[name][ch] = curve;
			totalKeys += numKeys;
		}
	}

	if (totalKeys == 0) {
		m_layers.removeAt(idx);
		return -1;
	}

	m_lastFrame = -1;
	return idx;
}

// ─── F-curve evaluation ─────────────────────────────────────────────────────

double AnimBlendEngine::evalCurve(const FCurve& curve, int frame)
{
	if (curve.isEmpty()) return 0.0;
	if (frame <= curve.first().frame) return curve.first().value;
	if (frame >= curve.last().frame) return curve.last().value;

	// Binary search
	int lo = 0, hi = curve.size() - 1;
	while (hi - lo > 1) {
		int mid = (lo + hi) / 2;
		if (curve[mid].frame <= frame) lo = mid;
		else hi = mid;
	}

	const BoneKeyframe& k0 = curve[lo];
	const BoneKeyframe& k1 = curve[hi];
	double t = (double)(frame - k0.frame) / (double)(k1.frame - k0.frame);
	return k0.value + (k1.value - k0.value) * t;
}

void AnimBlendEngine::insertKey(FCurve& curve, int frame, double value)
{
	for (int i = 0; i < curve.size(); i++) {
		if (curve[i].frame == frame) {
			curve[i].value = value;
			return;
		}
		if (curve[i].frame > frame) {
			curve.insert(i, BoneKeyframe(frame, value));
			return;
		}
	}
	curve.append(BoneKeyframe(frame, value));
}

// ─── Blend engine ───────────────────────────────────────────────────────────

static inline double snapshotChannel(const BoneSnapshot& s, const QString& ch)
{
	if (ch == "xRot")   return s.xRot;
	if (ch == "yRot")   return s.yRot;
	if (ch == "zRot")   return s.zRot;
	if (ch == "xPos")   return s.xPos;
	if (ch == "yPos")   return s.yPos;
	if (ch == "zPos")   return s.zPos;
	if (ch == "xScale") return s.xScale;
	if (ch == "yScale") return s.yScale;
	if (ch == "zScale") return s.zScale;
	if (ch == "scale")  return s.scale;
	return 0.0;
}

static inline void setSnapshotChannel(BoneSnapshot& s, const QString& ch, double v)
{
	if      (ch == "xRot")   s.xRot = v;
	else if (ch == "yRot")   s.yRot = v;
	else if (ch == "zRot")   s.zRot = v;
	else if (ch == "xPos")   s.xPos = v;
	else if (ch == "yPos")   s.yPos = v;
	else if (ch == "zPos")   s.zPos = v;
	else if (ch == "xScale") s.xScale = v;
	else if (ch == "yScale") s.yScale = v;
	else if (ch == "zScale") s.zScale = v;
	else if (ch == "scale")  s.scale = v;
}

PoseSnapshot AnimBlendEngine::evaluateAtFrame(int frame) const
{
	// Start from rest pose
	PoseSnapshot result = m_restPose;

	bool hasSolo = false;
	for (int i = 0; i < m_layers.size(); i++) {
		if (m_layers[i].solo) { hasSolo = true; break; }
	}

	// Apply layers bottom-to-top (index 0 = lowest priority)
	for (int li = 0; li < m_layers.size(); li++) {
		const AnimLayer& layer = m_layers[li];
		if (layer.muted) continue;
		if (hasSolo && !layer.solo) continue;
		if (layer.weight <= 0.0f) continue;

		float w = layer.weight;
		bool isOverride = (layer.mode == Override);

		QMap<QString, QMap<QString, FCurve>>::const_iterator bit;
		for (bit = layer.curves.constBegin(); bit != layer.curves.constEnd(); ++bit) {
			const QString& boneName = bit.key();

			// Mask check
			if (!BoneGroups::isBoneInMask(boneName, m_boneToGroup, layer.maskGroups))
				continue;
			if (!result.contains(boneName)) continue;

			BoneSnapshot& res = result[boneName];
			const BoneSnapshot& rest = m_restPose[boneName];
			const QMap<QString, FCurve>& boneCurves = bit.value();

			QMap<QString, FCurve>::const_iterator cit;
			for (cit = boneCurves.constBegin(); cit != boneCurves.constEnd(); ++cit) {
				const QString& ch = cit.key();
				const FCurve& curve = cit.value();
				if (curve.isEmpty()) continue;

				double val = evalCurve(curve, frame);
				double cur = snapshotChannel(res, ch);

				if (isOverride) {
					setSnapshotChannel(res, ch, cur + (val - cur) * w);
				} else {
					double restVal = snapshotChannel(rest, ch);
					setSnapshotChannel(res, ch, cur + (val - restVal) * w);
				}
			}
		}
	}

	return result;
}

PoseSnapshot AnimBlendEngine::evaluateExcludingLayer(int frame, int excludeIndex) const
{
	// Start from rest pose
	PoseSnapshot result = m_restPose;

	bool hasSolo = false;
	for (int i = 0; i < m_layers.size(); i++) {
		if (i == excludeIndex) continue;
		if (m_layers[i].solo) { hasSolo = true; break; }
	}

	for (int li = 0; li < m_layers.size(); li++) {
		if (li == excludeIndex) continue;

		const AnimLayer& layer = m_layers[li];
		if (layer.muted) continue;
		if (hasSolo && !layer.solo) continue;
		if (layer.weight <= 0.0f) continue;

		float w = layer.weight;
		bool isOverride = (layer.mode == Override);

		QMap<QString, QMap<QString, FCurve>>::const_iterator bit;
		for (bit = layer.curves.constBegin(); bit != layer.curves.constEnd(); ++bit) {
			const QString& boneName = bit.key();

			if (!BoneGroups::isBoneInMask(boneName, m_boneToGroup, layer.maskGroups))
				continue;
			if (!result.contains(boneName)) continue;

			BoneSnapshot& res = result[boneName];
			const BoneSnapshot& rest = m_restPose[boneName];
			const QMap<QString, FCurve>& boneCurves = bit.value();

			QMap<QString, FCurve>::const_iterator cit;
			for (cit = boneCurves.constBegin(); cit != boneCurves.constEnd(); ++cit) {
				const QString& ch = cit.key();
				const FCurve& curve = cit.value();
				if (curve.isEmpty()) continue;

				double val = evalCurve(curve, frame);
				double cur = snapshotChannel(res, ch);

				if (isOverride) {
					setSnapshotChannel(res, ch, cur + (val - cur) * w);
				} else {
					double restVal = snapshotChannel(rest, ch);
					setSnapshotChannel(res, ch, cur + (val - restVal) * w);
				}
			}
		}
	}

	return result;
}

PoseSnapshot AnimBlendEngine::captureScenePose() const
{
	PoseSnapshot snap;
	if (!m_skeleton) return snap;

	QList<DzNode*> nodes = getAnimNodes();
	for (int i = 0; i < nodes.size(); i++) {
		DzNode* node = nodes[i];
		if (!node) continue;

		BoneSnapshot s;
		DzFloatProperty* p;
		p = node->getXRotControl();   if (p) s.xRot   = p->getValue();
		p = node->getYRotControl();   if (p) s.yRot   = p->getValue();
		p = node->getZRotControl();   if (p) s.zRot   = p->getValue();
		p = node->getXPosControl();   if (p) s.xPos   = p->getValue();
		p = node->getYPosControl();   if (p) s.yPos   = p->getValue();
		p = node->getZPosControl();   if (p) s.zPos   = p->getValue();
		p = node->getXScaleControl(); if (p) s.xScale = p->getValue();
		p = node->getYScaleControl(); if (p) s.yScale = p->getValue();
		p = node->getZScaleControl(); if (p) s.zScale = p->getValue();
		p = node->getScaleControl();  if (p) s.scale  = p->getValue();
		snap.insert(node->getName(), s);
	}
	return snap;
}

// ─── Apply to scene ─────────────────────────────────────────────────────────

// Helper: set a property value without creating keyframes.
// Temporarily disables animation capability, sets the value,
// then re-enables it. This prevents DAZ auto-key from inserting
// keyframes during programmatic scrub updates.
static void setValueNoKey(DzFloatProperty* p, float val)
{
	if (!p) return;
	bool wasAnimatable = p->canAnimate();
	if (wasAnimatable) p->setCanAnimate(false);
	p->setValue(val);
	if (wasAnimatable) p->setCanAnimate(true);
}

int AnimBlendEngine::applyToScene(const PoseSnapshot& blended, bool suppressJCMs)
{
	if (!m_skeleton) return 0;

	if (suppressJCMs && !m_jcmsDisabled)
		setJCMsActive(false);

	QList<DzNode*> nodes = getAnimNodes();
	int written = 0;

	for (int i = 0; i < nodes.size(); i++) {
		DzNode* node = nodes[i];
		if (!node) continue;

		QString name = node->getName();
		if (!blended.contains(name)) continue;

		const BoneSnapshot& data = blended[name];

		// Dirty tracking — skip nodes that haven't changed
		if (m_lastApplied.contains(name)) {
			const BoneSnapshot& prev = m_lastApplied[name];
			bool dirty = false;
			if (fabs(data.xRot - prev.xRot) > 0.0001) dirty = true;
			else if (fabs(data.yRot - prev.yRot) > 0.0001) dirty = true;
			else if (fabs(data.zRot - prev.zRot) > 0.0001) dirty = true;
			else if (fabs(data.xPos - prev.xPos) > 0.0001) dirty = true;
			else if (fabs(data.yPos - prev.yPos) > 0.0001) dirty = true;
			else if (fabs(data.zPos - prev.zPos) > 0.0001) dirty = true;
			else if (fabs(data.xScale - prev.xScale) > 0.0001) dirty = true;
			else if (fabs(data.yScale - prev.yScale) > 0.0001) dirty = true;
			else if (fabs(data.zScale - prev.zScale) > 0.0001) dirty = true;
			else if (fabs(data.scale - prev.scale) > 0.0001) dirty = true;
			if (!dirty) continue;
		}

		// Use setValueNoKey to prevent DAZ auto-key from inserting
		// keyframes during scrub/playback evaluation.
		setValueNoKey(node->getXRotControl(),   (float)data.xRot);
		setValueNoKey(node->getYRotControl(),   (float)data.yRot);
		setValueNoKey(node->getZRotControl(),   (float)data.zRot);
		setValueNoKey(node->getXPosControl(),   (float)data.xPos);
		setValueNoKey(node->getYPosControl(),   (float)data.yPos);
		setValueNoKey(node->getZPosControl(),   (float)data.zPos);
		setValueNoKey(node->getXScaleControl(), (float)data.xScale);
		setValueNoKey(node->getYScaleControl(), (float)data.yScale);
		setValueNoKey(node->getZScaleControl(), (float)data.zScale);
		setValueNoKey(node->getScaleControl(),  (float)data.scale);

		written++;
		m_lastApplied[name] = data;
	}

	return written;
}

// ─── Bake to DAZ timeline ───────────────────────────────────────────────────

void AnimBlendEngine::bakeToDaz(int startFrame, int endFrame)
{
	if (!m_skeleton || !dzScene) return;

	DzTime fps = dzScene->getTimeStep();

	if (m_jcmsDisabled)
		setJCMsActive(true);

	QList<DzNode*> nodes = getAnimNodes();

	for (int f = startFrame; f <= endFrame; f++) {
		DzTime time = f * fps;
		PoseSnapshot blended = evaluateAtFrame(f);

		for (int i = 0; i < nodes.size(); i++) {
			DzNode* node = nodes[i];
			if (!node) continue;

			QString name = node->getName();
			if (!blended.contains(name)) continue;

			const BoneSnapshot& data = blended[name];
			DzFloatProperty* p;
			p = node->getXRotControl();   if (p) p->setValue(time, (float)data.xRot);
			p = node->getYRotControl();   if (p) p->setValue(time, (float)data.yRot);
			p = node->getZRotControl();   if (p) p->setValue(time, (float)data.zRot);
			p = node->getXPosControl();   if (p) p->setValue(time, (float)data.xPos);
			p = node->getYPosControl();   if (p) p->setValue(time, (float)data.yPos);
			p = node->getZPosControl();   if (p) p->setValue(time, (float)data.zPos);
			p = node->getXScaleControl(); if (p) p->setValue(time, (float)data.xScale);
			p = node->getYScaleControl(); if (p) p->setValue(time, (float)data.yScale);
			p = node->getZScaleControl(); if (p) p->setValue(time, (float)data.zScale);
			p = node->getScaleControl();  if (p) p->setValue(time, (float)data.scale);
		}
	}
}

// ─── Edit mode (timeline swap) ──────────────────────────────────────────────

bool AnimBlendEngine::isInEditMode() const { return m_editingLayerIndex >= 0; }
int AnimBlendEngine::editingLayerIndex() const { return m_editingLayerIndex; }

void AnimBlendEngine::clearAllTimelineKeys()
{
	if (!m_skeleton) return;

	QList<DzNode*> nodes = getAnimNodes();
	for (int i = 0; i < nodes.size(); i++) {
		DzNode* node = nodes[i];
		if (!node) continue;

		for (int c = 0; c < ALP_NUM_CHANNELS; c++) {
			DzFloatProperty* prop = getNodeChannelProp(node,
				QString::fromLatin1(ALP_CHANNELS[c]));
			if (prop && prop->getNumKeys() > 0)
				prop->deleteAllKeys();
		}
	}
}

void AnimBlendEngine::clearTimelineKeys()
{
	clearAllTimelineKeys();
}

void AnimBlendEngine::writeLayerToTimeline(int layerIndex)
{
	if (!m_skeleton || !dzScene) return;
	if (layerIndex < 0 || layerIndex >= m_layers.size()) return;

	DzTime fps = dzScene->getTimeStep();
	const AnimLayer& layer = m_layers[layerIndex];

	QList<DzNode*> nodes = getAnimNodes();
	for (int i = 0; i < nodes.size(); i++) {
		DzNode* node = nodes[i];
		if (!node) continue;

		QString name = node->getName();
		if (!layer.curves.contains(name)) continue;

		const QMap<QString, FCurve>& boneCurves = layer.curves[name];
		QMap<QString, FCurve>::const_iterator cit;
		for (cit = boneCurves.constBegin(); cit != boneCurves.constEnd(); ++cit) {
			DzFloatProperty* prop = getNodeChannelProp(node, cit.key());
			if (!prop) continue;

			const FCurve& curve = cit.value();
			for (int k = 0; k < curve.size(); k++) {
				DzTime time = curve[k].frame * fps;
				prop->setValue(time, (float)curve[k].value);
			}
		}
	}
}

void AnimBlendEngine::captureTimelineIntoLayer(int layerIndex)
{
	if (!m_skeleton || !dzScene) return;
	if (layerIndex < 0 || layerIndex >= m_layers.size()) return;

	DzTime fps = dzScene->getTimeStep();
	AnimLayer& layer = m_layers[layerIndex];
	layer.curves.clear();

	QList<DzNode*> nodes = getAnimNodes();
	for (int i = 0; i < nodes.size(); i++) {
		DzNode* node = nodes[i];
		if (!node) continue;

		QString name = node->getName();
		for (int c = 0; c < ALP_NUM_CHANNELS; c++) {
			QString ch = QString::fromLatin1(ALP_CHANNELS[c]);
			DzFloatProperty* prop = getNodeChannelProp(node, ch);
			if (!prop) continue;

			int numKeys = prop->getNumKeys();
			if (numKeys == 0) continue;

			FCurve curve;
			for (int k = 0; k < numKeys; k++) {
				DzTime keyTime = prop->getKeyTime(k);
				double keyVal = prop->getKeyValue(k);
				int frame = (int)((double)keyTime / (double)fps + 0.5);
				curve.append(BoneKeyframe(frame, keyVal));
			}
			layer.curves[name][ch] = curve;
		}
	}
}

void AnimBlendEngine::enterEditMode(int layerIndex)
{
	if (!m_skeleton) return;
	if (layerIndex < 0 || layerIndex >= m_layers.size()) return;

	// If already editing a different layer, exit first
	if (m_editingLayerIndex >= 0)
		exitEditMode();

	// Capture the figure's current visible pose BEFORE clearing the timeline.
	// This guarantees the figure won't snap to rest pose when the timeline is
	// wiped, even if no base layer was imported. evaluateExcludingLayer also
	// computes a context, but it's rest pose if there are no other layers
	// (or if base import failed) — the live snapshot is the safe fallback.
	PoseSnapshot scenePose = captureScenePose();

	// Auto-import base animation if no locked layer exists yet — preserves
	// timeline keys as a layer before clearAllTimelineKeys destroys them.
	bool hasBase = false;
	for (int i = 0; i < m_layers.size(); i++) {
		if (m_layers[i].locked && m_layers[i].keyCount() > 0) { hasBase = true; break; }
	}
	if (!hasBase) {
		int beforeCount = m_layers.size();
		int baseIdx = importBaseAnimation();
		// importBaseAnimation appends; if it found keys, the layer index
		// passed in still refers to the same logical layer (unchanged).
		Q_UNUSED(baseIdx);
		Q_UNUSED(beforeCount);
	}

	// Clear DAZ timeline, write the target layer's keys
	clearAllTimelineKeys();
	// Drain DAZ's deferred property re-evaluations triggered by the bulk
	// deleteAllKeys cascade — without this, our applyToScene below races the
	// resets and the figure ends up in rest pose after edit-mode entry.
	QApplication::processEvents();

	writeLayerToTimeline(layerIndex);
	QApplication::processEvents();

	m_editingLayerIndex = layerIndex;

	// At the instant of entering edit mode, freeze the figure to whatever
	// it visually was — the user expects to start posing on top of that
	// reference, not from rest pose. Subsequent scrubs use the layer blend
	// (evaluateExcludingLayer) so the just-imported base layer drives the
	// figure as the user navigates frames.
	m_lastApplied.clear();
	applyToScene(scenePose, false);
}

void AnimBlendEngine::exitEditMode()
{
	if (m_editingLayerIndex < 0) return;

	// Read timeline back into the layer
	captureTimelineIntoLayer(m_editingLayerIndex);

	// Clear timeline (runtime apply handles display)
	clearAllTimelineKeys();
	// Drain DAZ's deferred resets from the deleteAllKeys cascade.
	QApplication::processEvents();

	m_editingLayerIndex = -1;
	m_lastFrame = -1;  // force re-evaluate on next frame change

	// Reset dirty-tracking cache so the pane's subsequent applyCurrentBlend()
	// re-writes every bone — DAZ's reset cascade may have moved bones to
	// rest pose, but m_lastApplied still has our edit-mode values, which
	// would cause the dirty check to incorrectly skip writes.
	m_lastApplied.clear();
}

// ─── JCM control ────────────────────────────────────────────────────────────

void AnimBlendEngine::setJCMsActive(bool active)
{
	if (!m_skeleton) return;

	if (!m_jcmsCached)
		cacheJCMLinks();

	for (int i = 0; i < m_jcmLinks.size(); i++) {
		m_jcmLinks[i]->setActive(active);
	}

	m_jcmsDisabled = !active;
}

bool AnimBlendEngine::areJCMsDisabled() const { return m_jcmsDisabled; }

void AnimBlendEngine::cacheJCMLinks()
{
	m_jcmLinks.clear();
	if (!m_skeleton) return;

	DzObject* obj = m_skeleton->getObject();
	if (!obj) return;

	int numMods = obj->getNumModifiers();
	for (int i = 0; i < numMods; i++) {
		DzModifier* mod = obj->getModifier(i);
		if (!mod) continue;

		QString modName = mod->getName();
		if (!modName.startsWith("pJCM") && !modName.startsWith("CTRL"))
			continue;

		int numProps = mod->getNumProperties();
		for (int p = 0; p < numProps; p++) {
			DzProperty* prop = mod->getProperty(p);
			if (!prop) continue;

			int numCtrl = prop->getNumControllers();
			for (int c = 0; c < numCtrl; c++) {
				DzERCLink* link = qobject_cast<DzERCLink*>(prop->getController(c));
				if (link)
					m_jcmLinks.append(link);
			}
		}
	}

	m_jcmsCached = true;
}

// ─── Frame tracking ─────────────────────────────────────────────────────────

int AnimBlendEngine::lastFrame() const { return m_lastFrame; }
void AnimBlendEngine::setLastFrame(int f) { m_lastFrame = f; }

int AnimBlendEngine::currentFrame() const
{
	if (!dzScene) return 0;
	DzTime fps = dzScene->getTimeStep();
	return (int)((double)dzScene->getTime() / (double)fps + 0.5);
}
