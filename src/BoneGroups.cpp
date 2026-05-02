#include "BoneGroups.h"

#include <dzskeleton.h>
#include <dzbone.h>

// Static members
QMap<BoneGroups::Group, QStringList> BoneGroups::s_g8Bones;
QMap<BoneGroups::Group, QStringList> BoneGroups::s_g9Bones;
bool BoneGroups::s_initialized = false;

static const char* s_groupNames[] = {
	"hip", "torso", "headNeck",
	"leftArm", "rightArm", "leftHand", "rightHand",
	"leftLeg", "rightLeg"
};

static const char* s_groupLabels[] = {
	"Hip", "Torso", "H/N",
	"L.Arm", "R.Arm", "L.Hnd", "R.Hnd",
	"L.Leg", "R.Leg"
};

QString BoneGroups::groupName(Group g)
{
	if (g >= 0 && g < GroupCount)
		return QString::fromLatin1(s_groupNames[g]);
	return QString();
}

QString BoneGroups::groupLabel(Group g)
{
	if (g >= 0 && g < GroupCount)
		return QString::fromLatin1(s_groupLabels[g]);
	return QString();
}

QStringList BoneGroups::groupOrder()
{
	QStringList order;
	for (int i = 0; i < GroupCount; i++)
		order << QString::fromLatin1(s_groupNames[i]);
	return order;
}

QMap<QString, bool> BoneGroups::defaultMask()
{
	QMap<QString, bool> mask;
	for (int i = 0; i < GroupCount; i++)
		mask.insert(QString::fromLatin1(s_groupNames[i]), true);
	return mask;
}

BoneGroups::Generation BoneGroups::detectGeneration(DzSkeleton* skeleton)
{
	if (!skeleton)
		return Unknown;

	// G9 probes (underscore_lowercase)
	if (skeleton->findBone("l_thigh"))    return G9;
	if (skeleton->findBone("l_upperarm")) return G9;
	if (skeleton->findBone("spine1"))     return G9;

	// G8 probes (camelCase)
	if (skeleton->findBone("lThigh"))      return G8;
	if (skeleton->findBone("lShldr"))      return G8;
	if (skeleton->findBone("lThighBend"))  return G8;
	if (skeleton->findBone("lShldrBend"))  return G8;
	if (skeleton->findBone("abdomenLower")) return G8;
	if (skeleton->findBone("chestUpper"))   return G8;
	if (skeleton->findBone("chest_2"))      return G8;

	// Fallback: scan first 30 bones for naming pattern
	QObjectList bones = skeleton->getAllBones();
	int limit = qMin(bones.size(), 30);
	for (int i = 0; i < limit; i++) {
		DzBone* bone = qobject_cast<DzBone*>(bones[i]);
		if (!bone) continue;
		QString name = bone->getName();

		if (name.startsWith("l_") || name.startsWith("r_"))
			return G9;
		if (name.startsWith("lThigh") || name.startsWith("lShldr"))
			return G8;
		if (name == "abdomenLower" || name == "abdomen2")
			return G8;
	}

	return Unknown;
}

void BoneGroups::initData()
{
	if (s_initialized) return;
	s_initialized = true;

	// --- G8 bone groups ---
	s_g8Bones[Hip] = QStringList() << "hip";

	s_g8Bones[Torso] = QStringList()
		<< "pelvis" << "abdomenLower" << "abdomenUpper" << "abdomen2"
		<< "chest" << "chestLower" << "chestUpper" << "chest_2"
		<< "lCollar" << "rCollar"
		<< "lPectoral" << "rPectoral";

	s_g8Bones[HeadNeck] = QStringList()
		<< "neckLower" << "neckUpper" << "head"
		<< "lEye" << "rEye" << "lEyelidInner" << "rEyelidInner"
		<< "lEyelidLower" << "rEyelidLower" << "lEyelidOuter" << "rEyelidOuter"
		<< "lEyelidUpper" << "rEyelidUpper"
		<< "lowerFaceRig" << "upperFaceRig" << "lowerJaw"
		<< "lBrowInner" << "rBrowInner" << "lBrowMid" << "rBrowMid"
		<< "lBrowOuter" << "rBrowOuter"
		<< "lCheekLower" << "rCheekLower" << "lCheekUpper" << "rCheekUpper"
		<< "lLipCorner" << "rLipCorner"
		<< "lLipLowerInner" << "rLipLowerInner" << "lLipLowerOuter" << "rLipLowerOuter"
		<< "lLipUpperInner" << "rLipUpperInner" << "lLipUpperOuter" << "rLipUpperOuter"
		<< "lNasolabialLower" << "rNasolabialLower"
		<< "lNasolabialMid" << "rNasolabialMid"
		<< "lNasolabialUpper" << "rNasolabialUpper"
		<< "lNostril" << "rNostril" << "noseTip"
		<< "lSquintInner" << "rSquintInner" << "lSquintOuter" << "rSquintOuter"
		<< "lEar" << "rEar"
		<< "tongue01" << "tongue02" << "tongue03" << "tongue04"
		<< "MidNoseBridge";

	s_g8Bones[LeftArm] = QStringList()
		<< "lShldr" << "lShldrBend" << "lShldrTwist"
		<< "lForeArm" << "lForearmBend" << "lForearmTwist";

	s_g8Bones[RightArm] = QStringList()
		<< "rShldr" << "rShldrBend" << "rShldrTwist"
		<< "rForeArm" << "rForearmBend" << "rForearmTwist";

	s_g8Bones[LeftHand] = QStringList()
		<< "lHand" << "lCarpal1" << "lCarpal2" << "lCarpal3" << "lCarpal4"
		<< "lThumb1" << "lThumb2" << "lThumb3"
		<< "lIndex1" << "lIndex2" << "lIndex3"
		<< "lMid1" << "lMid2" << "lMid3"
		<< "lRing1" << "lRing2" << "lRing3"
		<< "lPinky1" << "lPinky2" << "lPinky3";

	s_g8Bones[RightHand] = QStringList()
		<< "rHand" << "rCarpal1" << "rCarpal2" << "rCarpal3" << "rCarpal4"
		<< "rThumb1" << "rThumb2" << "rThumb3"
		<< "rIndex1" << "rIndex2" << "rIndex3"
		<< "rMid1" << "rMid2" << "rMid3"
		<< "rRing1" << "rRing2" << "rRing3"
		<< "rPinky1" << "rPinky2" << "rPinky3";

	s_g8Bones[LeftLeg] = QStringList()
		<< "lThigh" << "lThighBend" << "lThighTwist"
		<< "lShin" << "lFoot" << "lMetatarsals" << "lToe"
		<< "lSmallToe4" << "lSmallToe3" << "lSmallToe2" << "lSmallToe1"
		<< "lBigToe" << "lSmallToe4_2" << "lBigToe_2";

	s_g8Bones[RightLeg] = QStringList()
		<< "rThigh" << "rThighBend" << "rThighTwist"
		<< "rShin" << "rFoot" << "rMetatarsals" << "rToe"
		<< "rSmallToe4" << "rSmallToe3" << "rSmallToe2" << "rSmallToe1"
		<< "rBigToe" << "rSmallToe4_2" << "rBigToe_2";

	// --- G9 bone groups ---
	s_g9Bones[Hip] = QStringList() << "hip";

	s_g9Bones[Torso] = QStringList()
		<< "pelvis" << "spine1" << "spine2" << "spine3" << "spine4"
		<< "l_shoulder" << "r_shoulder"
		<< "l_pectoral" << "r_pectoral";

	s_g9Bones[HeadNeck] = QStringList()
		<< "neck1" << "neck2" << "head"
		<< "l_eye" << "r_eye"
		<< "l_eyelid_inner" << "r_eyelid_inner"
		<< "l_eyelid_lower" << "r_eyelid_lower"
		<< "l_eyelid_outer" << "r_eyelid_outer"
		<< "l_eyelid_upper" << "r_eyelid_upper"
		<< "lower_face_rig" << "upper_face_rig" << "lower_jaw"
		<< "l_brow_inner" << "r_brow_inner"
		<< "l_brow_mid" << "r_brow_mid"
		<< "l_brow_outer" << "r_brow_outer"
		<< "l_cheek_lower" << "r_cheek_lower"
		<< "l_cheek_upper" << "r_cheek_upper"
		<< "l_lip_corner" << "r_lip_corner"
		<< "l_lip_lower" << "r_lip_lower"
		<< "l_lip_upper" << "r_lip_upper"
		<< "l_nostril" << "r_nostril" << "nose_tip"
		<< "l_ear" << "r_ear"
		<< "tongue1" << "tongue2" << "tongue3" << "tongue4";

	s_g9Bones[LeftArm] = QStringList()
		<< "l_upperarm" << "l_upperarmtwist1" << "l_upperarmtwist2"
		<< "l_forearm" << "l_forearmtwist1" << "l_forearmtwist2";

	s_g9Bones[RightArm] = QStringList()
		<< "r_upperarm" << "r_upperarmtwist1" << "r_upperarmtwist2"
		<< "r_forearm" << "r_forearmtwist1" << "r_forearmtwist2";

	s_g9Bones[LeftHand] = QStringList()
		<< "l_hand"
		<< "l_thumbmetacarpal" << "l_thumb1" << "l_thumb2"
		<< "l_indexmetacarpal" << "l_index1" << "l_index2" << "l_index3"
		<< "l_midmetacarpal" << "l_mid1" << "l_mid2" << "l_mid3"
		<< "l_ringmetacarpal" << "l_ring1" << "l_ring2" << "l_ring3"
		<< "l_pinkymetacarpal" << "l_pinky1" << "l_pinky2" << "l_pinky3";

	s_g9Bones[RightHand] = QStringList()
		<< "r_hand"
		<< "r_thumbmetacarpal" << "r_thumb1" << "r_thumb2"
		<< "r_indexmetacarpal" << "r_index1" << "r_index2" << "r_index3"
		<< "r_midmetacarpal" << "r_mid1" << "r_mid2" << "r_mid3"
		<< "r_ringmetacarpal" << "r_ring1" << "r_ring2" << "r_ring3"
		<< "r_pinkymetacarpal" << "r_pinky1" << "r_pinky2" << "r_pinky3";

	s_g9Bones[LeftLeg] = QStringList()
		<< "l_thigh" << "l_thightwist1" << "l_thightwist2"
		<< "l_shin" << "l_foot" << "l_metatarsal" << "l_toes"
		<< "l_bigtoe1" << "l_bigtoe2"
		<< "l_smalltoe1_1" << "l_smalltoe1_2"
		<< "l_smalltoe2_1" << "l_smalltoe2_2"
		<< "l_smalltoe3_1" << "l_smalltoe3_2"
		<< "l_smalltoe4_1" << "l_smalltoe4_2";

	s_g9Bones[RightLeg] = QStringList()
		<< "r_thigh" << "r_thightwist1" << "r_thightwist2"
		<< "r_shin" << "r_foot" << "r_metatarsal" << "r_toes"
		<< "r_bigtoe1" << "r_bigtoe2"
		<< "r_smalltoe1_1" << "r_smalltoe1_2"
		<< "r_smalltoe2_1" << "r_smalltoe2_2"
		<< "r_smalltoe3_1" << "r_smalltoe3_2"
		<< "r_smalltoe4_1" << "r_smalltoe4_2";
}

QStringList BoneGroups::bonesForGroup(Generation gen, Group g)
{
	initData();
	if (gen == G8) return s_g8Bones.value(g);
	if (gen == G9) return s_g9Bones.value(g);
	return QStringList();
}

QMap<QString, BoneGroups::Group> BoneGroups::buildBoneToGroupMap(Generation gen)
{
	initData();
	QMap<QString, Group> map;

	const QMap<Group, QStringList>& groupData = (gen == G9) ? s_g9Bones : s_g8Bones;
	QMap<Group, QStringList>::const_iterator it;
	for (it = groupData.constBegin(); it != groupData.constEnd(); ++it) {
		const QStringList& bones = it.value();
		for (int i = 0; i < bones.size(); i++) {
			map.insert(bones[i], it.key());
		}
	}

	return map;
}

bool BoneGroups::isBoneInMask(const QString& boneName,
                              const QMap<QString, Group>& boneToGroup,
                              const QMap<QString, bool>& maskGroups)
{
	if (!boneToGroup.contains(boneName))
		return false;  // Unknown bones are blocked — only mapped bones pass

	Group g = boneToGroup[boneName];
	QString gName = groupName(g);
	return maskGroups.value(gName, true);
}
