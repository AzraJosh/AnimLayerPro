#pragma once

#include <QtCore/QString>
#include <QtCore/QMap>
#include <QtCore/QList>
#include <QtCore/QSet>
#include <QtCore/QtAlgorithms>
#include <dzgeneraldefs.h>

// 10 channels — matches SwapProbe's validated set
static const char* ALP_CHANNELS[] = {
	"xRot", "yRot", "zRot",
	"xPos", "yPos", "zPos",
	"xScale", "yScale", "zScale",
	"scale"
};
static const int ALP_NUM_CHANNELS = 10;

struct BoneSnapshot {
	double xRot, yRot, zRot;
	double xPos, yPos, zPos;
	double xScale, yScale, zScale;
	double scale;
	BoneSnapshot()
		: xRot(0), yRot(0), zRot(0)
		, xPos(0), yPos(0), zPos(0)
		, xScale(1), yScale(1), zScale(1)
		, scale(1)
	{}
};

typedef QMap<QString, BoneSnapshot> PoseSnapshot;

struct BoneKeyframe {
	int frame;
	double value;
	BoneKeyframe() : frame(0), value(0) {}
	BoneKeyframe(int f, double v) : frame(f), value(v) {}
};

typedef QList<BoneKeyframe> FCurve;

enum BlendMode { Additive = 0, Override = 1 };

struct AnimLayer {
	int id;
	QString name;
	BlendMode mode;
	float weight;
	bool muted;
	bool solo;
	bool locked;
	QMap<QString, bool> maskGroups;

	// curves[boneName][channelName] = sorted keyframe list
	QMap<QString, QMap<QString, FCurve>> curves;

	AnimLayer()
		: id(0), mode(Additive), weight(1.0f)
		, muted(false), solo(false), locked(false)
	{}

	int keyCount() const {
		int n = 0;
		QMap<QString, QMap<QString, FCurve>>::const_iterator bit;
		for (bit = curves.constBegin(); bit != curves.constEnd(); ++bit) {
			QMap<QString, FCurve>::const_iterator cit;
			for (cit = bit.value().constBegin(); cit != bit.value().constEnd(); ++cit)
				n += cit.value().size();
		}
		return n;
	}

	int frameMin() const {
		int mn = INT_MAX;
		QMap<QString, QMap<QString, FCurve>>::const_iterator bit;
		for (bit = curves.constBegin(); bit != curves.constEnd(); ++bit) {
			QMap<QString, FCurve>::const_iterator cit;
			for (cit = bit.value().constBegin(); cit != bit.value().constEnd(); ++cit) {
				if (!cit.value().isEmpty() && cit.value().first().frame < mn)
					mn = cit.value().first().frame;
			}
		}
		return mn == INT_MAX ? 0 : mn;
	}

	int frameMax() const {
		int mx = INT_MIN;
		QMap<QString, QMap<QString, FCurve>>::const_iterator bit;
		for (bit = curves.constBegin(); bit != curves.constEnd(); ++bit) {
			QMap<QString, FCurve>::const_iterator cit;
			for (cit = bit.value().constBegin(); cit != bit.value().constEnd(); ++cit) {
				if (!cit.value().isEmpty() && cit.value().last().frame > mx)
					mx = cit.value().last().frame;
			}
		}
		return mx == INT_MIN ? 0 : mx;
	}

	// Sorted, deduplicated list of frames that have at least one key on any
	// bone/channel. Used to render diamond key markers on the block timeline.
	QList<int> keyedFrames() const {
		QSet<int> uniq;
		QMap<QString, QMap<QString, FCurve>>::const_iterator bit;
		for (bit = curves.constBegin(); bit != curves.constEnd(); ++bit) {
			QMap<QString, FCurve>::const_iterator cit;
			for (cit = bit.value().constBegin(); cit != bit.value().constEnd(); ++cit) {
				const FCurve& curve = cit.value();
				for (int i = 0; i < curve.size(); i++)
					uniq.insert(curve[i].frame);
			}
		}
		QList<int> out = uniq.toList();
		qSort(out);
		return out;
	}
};
