#pragma once

#include <QtCore/QString>
#include <QtCore/QStringList>
#include <QtCore/QMap>

class DzSkeleton;

class BoneGroups {
public:
	enum Group {
		Hip = 0, Torso, HeadNeck,
		LeftArm, RightArm, LeftHand, RightHand,
		LeftLeg, RightLeg,
		GroupCount
	};

	enum Generation { G8, G9, Unknown };

	static QString       groupName(Group g);
	static QString       groupLabel(Group g);
	static QStringList   groupOrder();
	static QMap<QString, bool> defaultMask();

	static Generation    detectGeneration(DzSkeleton* skeleton);
	static QStringList   bonesForGroup(Generation gen, Group g);
	static QMap<QString, Group> buildBoneToGroupMap(Generation gen);

	static bool isBoneInMask(const QString& boneName,
	                         const QMap<QString, Group>& boneToGroup,
	                         const QMap<QString, bool>& maskGroups);

private:
	static void initData();
	static QMap<Group, QStringList> s_g8Bones;
	static QMap<Group, QStringList> s_g9Bones;
	static bool s_initialized;
};
