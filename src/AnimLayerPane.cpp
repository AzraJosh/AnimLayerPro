#include "AnimLayerPane.h"
#include "LayerRowWidget.h"
#include "BlockTimelineWidget.h"
#include "alp_version.h"

#include <dzscene.h>
#include <dznode.h>
#include <dzskeleton.h>
#include <dzbone.h>

#include <QtGui/QVBoxLayout>
#include <QtGui/QHBoxLayout>
#include <QtGui/QScrollArea>
#include <QtGui/QFrame>
#include <QtGui/QLabel>
#include <QtGui/QPushButton>
#include <QtGui/QInputDialog>
#include <QtGui/QMessageBox>
#include <QtGui/QMenu>
#include <QtGui/QSpinBox>
#include <QtCore/QTimer>
#include <QtCore/QDateTime>

AnimLayerPane::AnimLayerPane()
	: DzPane("Anim Layer Pro")
	, m_figureLabel(NULL)
	, m_statusLabel(NULL)
	, m_rangeStartSpin(NULL)
	, m_rangeEndSpin(NULL)
	, m_totalSpin(NULL)
	, m_frameSpin(NULL)
	, m_fpsSpin(NULL)
	, m_editBanner(NULL)
	, m_editBannerLabel(NULL)
	, m_exitEditBtn(NULL)
	, m_timeline(NULL)
	, m_scrollArea(NULL)
	, m_scrollContent(NULL)
	, m_layerLayout(NULL)
	, m_addBtn(NULL)
	, m_bakeBtn(NULL)
	, m_selectedLayer(-1)
	, m_updatingUI(false)
	, m_isDragging(false)
	, m_lastScrubTime(0)
	, m_scrubbing(false)
{
	buildUI();

	if (dzScene) {
		connect(dzScene, SIGNAL(primarySelectionChanged(DzNode*)),
		        this,    SLOT(onSceneSelectionChanged()));
		connect(dzScene, SIGNAL(timeChanged(DzTime)),
		        this,    SLOT(onTimeChanged(DzTime)));
		connect(dzScene, SIGNAL(playRangeChanged(const DzTimeRange&)),
		        this,    SLOT(onPlayRangeChanged(const DzTimeRange&)));
		connect(dzScene, SIGNAL(animRangeChanged(const DzTimeRange&)),
		        this,    SLOT(onAnimRangeChanged(const DzTimeRange&)));
	}

	onSceneSelectionChanged();

	// Initial fit: mirror the current play range, populate info strip
	if (dzScene) {
		onPlayRangeChanged(dzScene->getPlayRange());
		refreshTimelineInfo();
	}
}

AnimLayerPane::~AnimLayerPane()
{
	// Disconnect scene signals first — during app shutdown the skeleton
	// may already be destroyed, so any signal-triggered access would
	// dereference a dangling pointer.
	if (dzScene) {
		disconnect(dzScene, 0, this, 0);
	}

	// Guard against dangling skeleton during app teardown
	if (m_engine.isFigureValid()) {
		if (m_engine.isInEditMode())
			m_engine.exitEditMode();
		if (m_engine.areJCMsDisabled())
			m_engine.setJCMsActive(true);
	}
}

// ─── Build UI ───────────────────────────────────────────────────────────────

void AnimLayerPane::buildUI()
{
	QWidget* content = new QWidget(this);
	QVBoxLayout* mainLayout = new QVBoxLayout(content);
	mainLayout->setSpacing(4);
	mainLayout->setMargin(6);

	// Figure info
	m_figureLabel = new QLabel("<b>No figure selected</b>", content);
	mainLayout->addWidget(m_figureLabel);

	// Separator
	QFrame* sep1 = new QFrame(content);
	sep1->setFrameShape(QFrame::HLine);
	sep1->setFrameShadow(QFrame::Sunken);
	mainLayout->addWidget(sep1);

	// Edit mode banner (hidden by default)
	m_editBanner = new QWidget(content);
	QHBoxLayout* bannerLayout = new QHBoxLayout(m_editBanner);
	bannerLayout->setMargin(4);
	m_editBannerLabel = new QLabel("", m_editBanner);
	m_editBannerLabel->setWordWrap(true);
	m_editBannerLabel->setStyleSheet("color: #FF8800; font-weight: bold;");
	bannerLayout->addWidget(m_editBannerLabel);
	m_exitEditBtn = new QPushButton("Exit Edit Mode", m_editBanner);
	connect(m_exitEditBtn, SIGNAL(clicked()), this, SLOT(onExitEditMode()));
	bannerLayout->addWidget(m_exitEditBtn);
	m_editBanner->setLayout(bannerLayout);
	m_editBanner->hide();
	mainLayout->addWidget(m_editBanner);

	// Timeline info row — editable, mirrors main DAZ timeline.
	// Each field commits on Enter or focus-out (editingFinished).
	{
		QHBoxLayout* infoRow = new QHBoxLayout();
		infoRow->setSpacing(4);
		infoRow->setMargin(0);

		QLabel* lblRange = new QLabel("Range:", content);
		m_rangeStartSpin = new QSpinBox(content);
		m_rangeStartSpin->setRange(0, 999999);
		m_rangeStartSpin->setMaximumWidth(70);
		m_rangeStartSpin->setKeyboardTracking(false);
		QLabel* lblDash  = new QLabel("-", content);
		m_rangeEndSpin = new QSpinBox(content);
		m_rangeEndSpin->setRange(0, 999999);
		m_rangeEndSpin->setMaximumWidth(70);
		m_rangeEndSpin->setKeyboardTracking(false);
		QLabel* sepA = new QLabel("|", content);
		sepA->setStyleSheet("color: #555;");

		QLabel* lblTotal = new QLabel("Total:", content);
		m_totalSpin = new QSpinBox(content);
		m_totalSpin->setRange(1, 999999);
		m_totalSpin->setMaximumWidth(70);
		m_totalSpin->setKeyboardTracking(false);
		QLabel* sepB = new QLabel("|", content);
		sepB->setStyleSheet("color: #555;");

		QLabel* lblFrame = new QLabel("Frame:", content);
		m_frameSpin = new QSpinBox(content);
		m_frameSpin->setRange(0, 999999);
		m_frameSpin->setMaximumWidth(70);
		m_frameSpin->setKeyboardTracking(false);
		QLabel* sepC = new QLabel("|", content);
		sepC->setStyleSheet("color: #555;");

		QLabel* lblFps = new QLabel("FPS:", content);
		m_fpsSpin = new QSpinBox(content);
		m_fpsSpin->setRange(1, 240);
		m_fpsSpin->setMaximumWidth(60);
		m_fpsSpin->setKeyboardTracking(false);

		infoRow->addWidget(lblRange);
		infoRow->addWidget(m_rangeStartSpin);
		infoRow->addWidget(lblDash);
		infoRow->addWidget(m_rangeEndSpin);
		infoRow->addWidget(sepA);
		infoRow->addWidget(lblTotal);
		infoRow->addWidget(m_totalSpin);
		infoRow->addWidget(sepB);
		infoRow->addWidget(lblFrame);
		infoRow->addWidget(m_frameSpin);
		infoRow->addWidget(sepC);
		infoRow->addWidget(lblFps);
		infoRow->addWidget(m_fpsSpin);
		infoRow->addStretch();

		// valueChanged(int) + keyboardTracking=false fires on Enter, focus-out,
		// AND arrow-button clicks — but not on every keystroke while typing.
		connect(m_rangeStartSpin, SIGNAL(valueChanged(int)), this, SLOT(onRangeStartEdited()));
		connect(m_rangeEndSpin,   SIGNAL(valueChanged(int)), this, SLOT(onRangeEndEdited()));
		connect(m_totalSpin,      SIGNAL(valueChanged(int)), this, SLOT(onTotalEdited()));
		connect(m_frameSpin,      SIGNAL(valueChanged(int)), this, SLOT(onFrameEdited()));
		connect(m_fpsSpin,        SIGNAL(valueChanged(int)), this, SLOT(onFpsEdited()));

		mainLayout->addLayout(infoRow);
	}

	// Block timeline widget
	m_timeline = new BlockTimelineWidget(content);
	m_timeline->setMinimumHeight(80);
	m_timeline->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
	connect(m_timeline, SIGNAL(layerSelected(int)),     this, SLOT(onSelectClicked(int)));
	connect(m_timeline, SIGNAL(layerEditRequested(int)), this, SLOT(onEditClicked(int)));
	connect(m_timeline, SIGNAL(frameChanged(int)),      this, SLOT(onTimelineFrameChanged(int)));
	mainLayout->addWidget(m_timeline);

	// Scrollable layer list
	m_scrollArea = new QScrollArea(content);
	m_scrollContent = new QWidget(m_scrollArea);
	m_layerLayout = new QVBoxLayout(m_scrollContent);
	m_layerLayout->setSpacing(0);
	m_layerLayout->setMargin(0);
	m_layerLayout->addStretch();
	m_scrollContent->setLayout(m_layerLayout);
	m_scrollArea->setWidget(m_scrollContent);
	m_scrollArea->setWidgetResizable(true);
	m_scrollArea->setMinimumHeight(120);
	mainLayout->addWidget(m_scrollArea, 1);

	// Separator
	QFrame* sep2 = new QFrame(content);
	sep2->setFrameShape(QFrame::HLine);
	sep2->setFrameShadow(QFrame::Sunken);
	mainLayout->addWidget(sep2);

	// Single bottom row: + New Layer | spacer | Bake
	// Per-layer ops (move/delete/rename) live in the right-click context menu.
	QHBoxLayout* btnRow = new QHBoxLayout();
	m_addBtn  = new QPushButton("+ New Layer", content);
	m_bakeBtn = new QPushButton("Bake to Timeline", content);
	connect(m_addBtn,  SIGNAL(clicked()), this, SLOT(onAddLayer()));
	connect(m_bakeBtn, SIGNAL(clicked()), this, SLOT(onBake()));
	btnRow->addWidget(m_addBtn);
	btnRow->addStretch();
	btnRow->addWidget(m_bakeBtn);
	mainLayout->addLayout(btnRow);

	// Status
	m_statusLabel = new QLabel("Ready", content);
	m_statusLabel->setWordWrap(true);
	mainLayout->addWidget(m_statusLabel);

	// Outer scroll wrapper
	QScrollArea* outerScroll = new QScrollArea(this);
	outerScroll->setWidget(content);
	outerScroll->setWidgetResizable(true);

	QVBoxLayout* outerLayout = new QVBoxLayout(this);
	outerLayout->setMargin(0);
	outerLayout->addWidget(outerScroll);
	setLayout(outerLayout);
}

// ─── Figure binding ─────────────────────────────────────────────────────────

// Find a DzSkeleton anchored to the user's selection that actually has bones.
//
// In complex scenes (many followers, geografts, scene subsets), the pointer
// returned by qobject_cast<DzSkeleton*>(getPrimarySelection()) can be a stale
// handle that reports 0 bones / 0 children even when the live figure has
// bones. The fix is to re-resolve through dzScene->findSkeleton(name) which
// gives the scene's authoritative live instance.
static DzSkeleton* findBestSkeleton(DzNode* startNode)
{
	if (!startNode) return NULL;

	// Step 1: get a candidate skeleton from the selection. Try direct cast,
	// then DzNode::getSkeleton(), then walk up the parent chain.
	DzSkeleton* candidate = qobject_cast<DzSkeleton*>(startNode);
	if (!candidate) candidate = startNode->getSkeleton();
	if (!candidate) {
		DzNode* cur = startNode->getNodeParent();
		while (cur && !candidate) {
			candidate = qobject_cast<DzSkeleton*>(cur);
			cur = cur->getNodeParent();
		}
	}
	if (!candidate) return NULL;

	// Step 2: re-resolve through the scene's authoritative skeleton list. If
	// that lookup returns a different (working) pointer with bones, use it.
	if (dzScene) {
		DzSkeleton* live = dzScene->findSkeleton(candidate->getName());
		if (live && live->getAllBones().size() > 0)
			return live;
	}

	// Fall back to the candidate (caller will report 0 bones if applicable).
	return candidate;
}

void AnimLayerPane::bindToFigure()
{
	if (!dzScene) return;

	DzNode* node = dzScene->getPrimarySelection();
	DzSkeleton* skel = findBestSkeleton(node);

	if (!skel) {
		refreshFigureInfo();
		return;
	}

	// Already bound to this figure with a working bone list?
	// (Skip the early-return if our cached bind has 0 bones — we want to
	// retry init in case the previous attempt landed on a stale handle.)
	if (m_engine.isFigureValid()
	    && m_engine.getFigureName() == skel->getName()
	    && m_engine.getBoneCount() > 0)
	{
		refreshFigureInfo();
		return;
	}

	// Exit edit mode on previous figure
	if (m_engine.isInEditMode())
		m_engine.exitEditMode();

	if (m_engine.init(skel)) {
		if (m_timeline) m_timeline->setEngine(&m_engine);

		int boneCount = m_engine.getBoneCount();
		if (boneCount == 0) {
			// Try a couple of recovery paths first.
			// 1) update() — wakes up lazy-loaded rigs.
			skel->update();
			boneCount = skel->getAllBones().size();

			// 2) Walk the dedicated skeleton list — find ANY scene skeleton with bones.
			DzSkeleton* recovered = NULL;
			QString skelDump;
			int numSkels = dzScene->getNumSkeletons();
			for (int i = 0; i < numSkels; i++) {
				DzSkeleton* s = dzScene->getSkeleton(i);
				if (!s) continue;
				int bc = s->getAllBones().size();
				if (i < 5) {
					if (!skelDump.isEmpty()) skelDump += ", ";
					skelDump += QString("%1=%2").arg(s->getName()).arg(bc);
				}
				if (bc > 0 && !recovered) recovered = s;
			}

			if (recovered && recovered != skel) {
				// Re-init on the recovered figure.
				if (m_engine.init(recovered)) {
					skel = recovered;
					boneCount = m_engine.getBoneCount();
				}
			}

			if (boneCount == 0) {
				QString diag = QString("0 bones on %1 | scene skels (%2): %3")
					.arg(skel->getName()).arg(numSkels).arg(skelDump);
				setStatus(diag);
			}
			else {
				int baseIdx = m_engine.importBaseAnimation();
				if (baseIdx >= 0) {
					m_selectedLayer = baseIdx;
					setStatus(QString("Recovered figure %1 — imported %2 keys (%3 bones)")
						.arg(skel->getName())
						.arg(m_engine.layerAt(baseIdx).keyCount())
						.arg(boneCount));
				} else {
					setStatus(QString("Recovered figure %1 (%2 bones, no keys)")
						.arg(skel->getName()).arg(boneCount));
				}
			}
		}
		else {
			// Auto-import base animation if timeline has keys
			int baseIdx = m_engine.importBaseAnimation();
			if (baseIdx >= 0) {
				m_selectedLayer = baseIdx;
				setStatus(QString("Imported base animation: %1 keys (%2 bones)")
					.arg(m_engine.layerAt(baseIdx).keyCount()).arg(boneCount));
			} else {
				setStatus(QString("Bound to %1 (%2 bones, no animation keys)")
					.arg(m_engine.getFigureLabel()).arg(boneCount));
			}
		}
	}

	rebuildLayerRows();
	refreshFigureInfo();
}

// ─── Scene selection changed ────────────────────────────────────────────────

void AnimLayerPane::onSceneSelectionChanged()
{
	// Auto-exit edit mode when switching figures
	if (m_engine.isInEditMode()) {
		m_engine.exitEditMode();
		m_editBanner->hide();
	}
	bindToFigure();
}

// ─── Time changed (frame-change handler) ────────────────────────────────────

void AnimLayerPane::onTimeChanged(DzTime time)
{
	Q_UNUSED(time);

	// Always refresh playhead + info strip, even with no layers/figure.
	int sceneFrame = 0;
	if (dzScene) {
		double tpf = (double)dzScene->getTimeStep();
		if (tpf > 0.0)
			sceneFrame = (int)((double)dzScene->getTime() / tpf + 0.5);
	}
	if (m_timeline) m_timeline->setCurrentFrame(sceneFrame);
	refreshTimelineInfo();

	if (!m_engine.isFigureValid()) return;
	if (m_engine.layerCount() == 0) return;
	int frame = m_engine.currentFrame();

	// In edit mode: apply other-layers blend so figure stays posed
	if (m_engine.isInEditMode()) {
		if (frame != m_engine.lastFrame()) {
			m_engine.setLastFrame(frame);
			PoseSnapshot context = m_engine.evaluateExcludingLayer(
				frame, m_engine.editingLayerIndex());
			m_engine.applyToScene(context, true);
		}
		return;
	}

	if (frame == m_engine.lastFrame()) {
		// Same frame — check for scrub stop
		if (m_scrubbing) {
			qint64 now = QDateTime::currentMSecsSinceEpoch();
			if ((now - m_lastScrubTime) > 200) {
				m_scrubbing = false;
				if (m_engine.areJCMsDisabled())
					m_engine.setJCMsActive(true);
				// Re-apply with JCMs enabled
				PoseSnapshot blended = m_engine.evaluateAtFrame(frame);
				m_engine.applyToScene(blended, false);
			}
		}
		return;
	}

	m_engine.setLastFrame(frame);
	m_scrubbing = true;
	m_lastScrubTime = QDateTime::currentMSecsSinceEpoch();

	PoseSnapshot blended = m_engine.evaluateAtFrame(frame);
	m_engine.applyToScene(blended, true);
}

// ─── Play range changed (mirror DAZ main timeline visible range) ────────────

void AnimLayerPane::onPlayRangeChanged(const DzTimeRange& range)
{
	if (!m_timeline || !dzScene) return;

	double fps = (double)dzScene->getTimeStep();
	if (fps <= 0.0) return;

	int startFrame = (int)((double)range.getStart() / fps + 0.5);
	int endFrame   = (int)((double)range.getEnd()   / fps + 0.5);

	m_timeline->setFrameRange(startFrame, endFrame);
	refreshTimelineInfo();
}

void AnimLayerPane::onAnimRangeChanged(const DzTimeRange& /*range*/)
{
	refreshTimelineInfo();
}

void AnimLayerPane::refreshTimelineInfo()
{
	if (!dzScene || !m_rangeStartSpin) return;

	double tpf = (double)dzScene->getTimeStep();
	if (tpf <= 0.0) return;

	DzTimeRange play = dzScene->getPlayRange();
	DzTimeRange anim = dzScene->getAnimRange();

	int playStart  = (int)((double)play.getStart() / tpf + 0.5);
	int playEnd    = (int)((double)play.getEnd()   / tpf + 0.5);
	int animStart  = (int)((double)anim.getStart() / tpf + 0.5);
	int animEnd    = (int)((double)anim.getEnd()   / tpf + 0.5);
	int total      = animEnd - animStart + 1;
	int curFrame   = (int)((double)dzScene->getTime() / tpf + 0.5);
	int fps        = (int)(((double)DZ_TICKS_PER_SECOND / tpf) + 0.5);

	// Block signals so setValue() doesn't trigger our editingFinished slots.
	m_rangeStartSpin->blockSignals(true);
	m_rangeEndSpin->blockSignals(true);
	m_totalSpin->blockSignals(true);
	m_frameSpin->blockSignals(true);
	m_fpsSpin->blockSignals(true);

	m_rangeStartSpin->setValue(playStart);
	m_rangeEndSpin->setValue(playEnd);
	m_totalSpin->setValue(qMax(1, total));
	m_frameSpin->setValue(curFrame);
	if (fps > 0) m_fpsSpin->setValue(fps);

	m_rangeStartSpin->blockSignals(false);
	m_rangeEndSpin->blockSignals(false);
	m_totalSpin->blockSignals(false);
	m_frameSpin->blockSignals(false);
	m_fpsSpin->blockSignals(false);
}

// ─── Editable timeline-info field handlers ──────────────────────────────────

void AnimLayerPane::onRangeStartEdited()
{
	if (!dzScene || !m_rangeStartSpin) return;
	double tpf = (double)dzScene->getTimeStep();
	if (tpf <= 0.0) return;

	int startFrame = m_rangeStartSpin->value();
	int endFrame   = m_rangeEndSpin->value();
	if (endFrame < startFrame) endFrame = startFrame;

	dzScene->setPlayRange(DzTimeRange(
		(DzTime)(startFrame * tpf),
		(DzTime)(endFrame   * tpf)));
}

void AnimLayerPane::onRangeEndEdited()
{
	if (!dzScene || !m_rangeEndSpin) return;
	double tpf = (double)dzScene->getTimeStep();
	if (tpf <= 0.0) return;

	int startFrame = m_rangeStartSpin->value();
	int endFrame   = m_rangeEndSpin->value();
	if (endFrame < startFrame) endFrame = startFrame;

	dzScene->setPlayRange(DzTimeRange(
		(DzTime)(startFrame * tpf),
		(DzTime)(endFrame   * tpf)));
}

void AnimLayerPane::onTotalEdited()
{
	if (!dzScene || !m_totalSpin) return;
	double tpf = (double)dzScene->getTimeStep();
	if (tpf <= 0.0) return;

	int total = qMax(1, m_totalSpin->value());

	// Preserve current animStart, set animEnd so (end - start + 1) == total.
	DzTimeRange anim = dzScene->getAnimRange();
	int animStartFrame = (int)((double)anim.getStart() / tpf + 0.5);
	int animEndFrame   = animStartFrame + total - 1;

	dzScene->setAnimRange(DzTimeRange(
		(DzTime)(animStartFrame * tpf),
		(DzTime)(animEndFrame   * tpf)));
}

void AnimLayerPane::onFrameEdited()
{
	if (!dzScene || !m_frameSpin) return;
	double tpf = (double)dzScene->getTimeStep();
	if (tpf <= 0.0) return;

	int frame = m_frameSpin->value();
	dzScene->setTime((DzTime)(frame * tpf));
}

void AnimLayerPane::onFpsEdited()
{
	if (!dzScene || !m_fpsSpin) return;

	int fps = m_fpsSpin->value();
	if (fps <= 0) return;

	// ticksPerFrame = ticksPerSecond / framesPerSecond
	int ticksPerFrame = (int)(((double)DZ_TICKS_PER_SECOND / (double)fps) + 0.5);
	if (ticksPerFrame < 1) ticksPerFrame = 1;
	dzScene->setTimeStep((DzTime)ticksPerFrame);

	// Changing tpf shifts every frame's tick value — refresh the strip
	// so the other fields display the correct frame numbers.
	refreshTimelineInfo();
}

// ─── Layer row signals ──────────────────────────────────────────────────────

void AnimLayerPane::onModeToggled(int index)
{
	if (index < 0 || index >= m_engine.layerCount()) return;
	AnimLayer& layer = m_engine.layerAt(index);
	layer.mode = (layer.mode == Additive) ? Override : Additive;
	m_engine.setLastFrame(-1);
	refreshLayerDisplay();
	applyCurrentBlend(false);
}

void AnimLayerPane::onWeightChanged(int index)
{
	if (m_updatingUI) return;
	if (index < 0 || index >= m_engine.layerCount()) return;
	if (index >= m_layerRows.size()) return;

	int sliderVal = m_layerRows[index]->weightValue();
	m_engine.layerAt(index).weight = sliderVal / 100.0f;
	m_engine.setLastFrame(-1);

	applyCurrentBlend(m_isDragging);
}

void AnimLayerPane::onWeightDragStart(int index)
{
	Q_UNUSED(index);
	m_isDragging = true;
	m_engine.setJCMsActive(false);
}

void AnimLayerPane::onWeightDragEnd(int index)
{
	Q_UNUSED(index);
	m_isDragging = false;
	m_engine.setJCMsActive(true);
	applyCurrentBlend(false);
}

void AnimLayerPane::onMuteClicked(int index)
{
	if (index < 0 || index >= m_engine.layerCount()) return;
	AnimLayer& layer = m_engine.layerAt(index);
	layer.muted = !layer.muted;
	m_engine.setLastFrame(-1);
	refreshLayerDisplay();
	applyCurrentBlend(false);
}

void AnimLayerPane::onSoloClicked(int index)
{
	if (index < 0 || index >= m_engine.layerCount()) return;
	AnimLayer& layer = m_engine.layerAt(index);
	layer.solo = !layer.solo;
	m_engine.setLastFrame(-1);
	refreshLayerDisplay();
	applyCurrentBlend(false);
}

void AnimLayerPane::onEditClicked(int index)
{
	if (index < 0 || index >= m_engine.layerCount()) return;

	AnimLayer& layer = m_engine.layerAt(index);
	if (layer.locked) {
		setStatus("Layer is locked - unlock to edit");
		return;
	}

	// Hard guard: if bone enumeration failed, entering edit mode would
	// destroy the DAZ timeline keys (clearAllTimelineKeys) without writing
	// anything back, since we have no bones to write to.
	if (m_engine.getBoneCount() == 0) {
		setStatus("Cannot edit — no bones detected on this figure. "
		          "Try selecting the figure node directly and re-binding.");
		return;
	}

	if (m_engine.isInEditMode()) {
		if (m_engine.editingLayerIndex() == index) {
			// Toggle off — exit edit mode
			onExitEditMode();
			return;
		}
		// Switching to different layer — exit current first
		m_engine.exitEditMode();
	}

	m_engine.enterEditMode(index);

	// Show banner
	m_editBannerLabel->setText(
		QString("EDITING \"%1\" - timeline shows this layer's keys.\n"
		        "Use DAZ timeline / dope sheet to edit.")
		.arg(layer.name));
	m_editBanner->show();

	refreshLayerDisplay();
	setStatus(QString("Edit mode: %1").arg(layer.name));
}

void AnimLayerPane::onLockToggled(int index)
{
	if (index < 0 || index >= m_engine.layerCount()) return;
	AnimLayer& layer = m_engine.layerAt(index);
	layer.locked = !layer.locked;
	refreshLayerDisplay();
}

void AnimLayerPane::onMaskClicked(int index)
{
	if (index < 0 || index >= m_engine.layerCount()) return;

	AnimLayer& layer = m_engine.layerAt(index);

	// Build popup menu with checkable body-part items
	QMenu menu(this);
	QStringList order = BoneGroups::groupOrder();

	QList<QAction*> actions;
	for (int g = 0; g < order.size(); g++) {
		QAction* act = menu.addAction(BoneGroups::groupLabel(
			static_cast<BoneGroups::Group>(g)));
		act->setCheckable(true);
		act->setChecked(layer.maskGroups.value(order[g], true));
		act->setData(order[g]);
		actions.append(act);
	}

	menu.addSeparator();
	QAction* allAct = menu.addAction("All");
	QAction* noneAct = menu.addAction("None");

	QAction* chosen = menu.exec(QCursor::pos());
	if (!chosen) return;

	if (chosen == allAct) {
		for (int g = 0; g < order.size(); g++)
			layer.maskGroups[order[g]] = true;
	} else if (chosen == noneAct) {
		for (int g = 0; g < order.size(); g++)
			layer.maskGroups[order[g]] = false;
	} else {
		QString gName = chosen->data().toString();
		layer.maskGroups[gName] = chosen->isChecked();
	}

	m_engine.setLastFrame(-1);
	refreshLayerDisplay();
	applyCurrentBlend(false);
}

void AnimLayerPane::onSelectClicked(int index)
{
	if (index < 0 || index >= m_engine.layerCount()) return;
	m_selectedLayer = index;
	refreshLayerDisplay();
}

// ─── Timeline widget ─────────────────────────────────────────────────────────

void AnimLayerPane::onTimelineFrameChanged(int frame)
{
	if (!dzScene) return;
	DzTime fps = dzScene->getTimeStep();
	dzScene->setTime((DzTime)frame * fps);
}

// ─── Bottom button slots ────────────────────────────────────────────────────

void AnimLayerPane::onAddLayer()
{
	if (!m_engine.isFigureValid()) {
		setStatus("No figure bound");
		return;
	}
	// New layers default to Override; user can flip via the OVR/ADD toggle on the row.
	int idx = m_engine.addLayer(
		QString("Layer %1").arg(m_engine.layerCount() + 1), Override);
	m_selectedLayer = idx;
	rebuildLayerRows();
	refreshFigureInfo();
	setStatus(QString("Created \"%1\"").arg(m_engine.layerAt(idx).name));
}

void AnimLayerPane::onLayerRenamed(int index, const QString& newName)
{
	if (index < 0 || index >= m_engine.layerCount()) return;
	m_engine.layerAt(index).name = newName;
	refreshLayerDisplay();
	setStatus(QString("Renamed to \"%1\"").arg(newName));
}

void AnimLayerPane::onLayerContextMenu(int index, const QPoint& globalPos)
{
	if (index < 0 || index >= m_engine.layerCount()) return;

	// Right-click selects the row first so the action targets the right layer.
	if (m_selectedLayer != index) {
		m_selectedLayer = index;
		refreshLayerDisplay();
	}

	QMenu menu(this);
	QAction* actMoveUp   = menu.addAction("Move Up");
	QAction* actMoveDown = menu.addAction("Move Down");
	menu.addSeparator();
	QAction* actRename   = menu.addAction("Rename...");
	QAction* actDelete   = menu.addAction("Delete");

	int last = m_engine.layerCount() - 1;
	actMoveUp->setEnabled(index < last);
	actMoveDown->setEnabled(index > 0);

	QAction* chosen = menu.exec(globalPos);
	if (chosen == actMoveUp)        onMoveUp();
	else if (chosen == actMoveDown) onMoveDown();
	else if (chosen == actRename)   onRename();
	else if (chosen == actDelete)   onDelete();
}

void AnimLayerPane::onMoveUp()
{
	if (m_selectedLayer < 0 || m_selectedLayer >= m_engine.layerCount() - 1) return;
	m_engine.moveLayerUp(m_selectedLayer);
	m_selectedLayer++;
	m_engine.setLastFrame(-1);
	refreshLayerDisplay();
	applyCurrentBlend(false);
}

void AnimLayerPane::onMoveDown()
{
	if (m_selectedLayer < 1 || m_selectedLayer >= m_engine.layerCount()) return;
	m_engine.moveLayerDown(m_selectedLayer);
	m_selectedLayer--;
	m_engine.setLastFrame(-1);
	refreshLayerDisplay();
	applyCurrentBlend(false);
}

void AnimLayerPane::onDelete()
{
	if (m_selectedLayer < 0 || m_selectedLayer >= m_engine.layerCount()) {
		setStatus("No layer selected");
		return;
	}
	QString name = m_engine.layerAt(m_selectedLayer).name;

	int ret = QMessageBox::question(this, "Delete Layer",
		QString("Delete \"%1\"?").arg(name),
		QMessageBox::Yes | QMessageBox::No);
	if (ret != QMessageBox::Yes) return;

	m_engine.removeLayer(m_selectedLayer);
	if (m_selectedLayer >= m_engine.layerCount())
		m_selectedLayer = m_engine.layerCount() - 1;

	m_engine.setLastFrame(-1);
	rebuildLayerRows();
	refreshFigureInfo();
	applyCurrentBlend(false);
	setStatus(QString("Deleted \"%1\"").arg(name));
}

void AnimLayerPane::onRename()
{
	if (m_selectedLayer < 0 || m_selectedLayer >= m_engine.layerCount()) {
		setStatus("No layer selected");
		return;
	}
	// Find the row widget for this layer and trigger inline edit (same as double-click).
	for (int i = 0; i < m_layerRows.size(); i++) {
		if (m_layerRows[i]->index() == m_selectedLayer) {
			m_layerRows[i]->beginRename();
			return;
		}
	}
}

void AnimLayerPane::onBake()
{
	if (!m_engine.isFigureValid() || m_engine.layerCount() == 0) {
		setStatus("Nothing to bake");
		return;
	}

	if (m_engine.isInEditMode())
		m_engine.exitEditMode();

	DzTimeRange range = dzScene->getPlayRange();
	DzTime fps = dzScene->getTimeStep();
	int sf = (int)((double)range.getStart() / (double)fps + 0.5);
	int ef = (int)((double)range.getEnd() / (double)fps + 0.5);

	int ret = QMessageBox::question(this, "Bake to Timeline",
		QString("Bake blended result to DAZ timeline?\nFrames %1-%2\n"
		        "This writes keyframes to every bone at every frame.")
		.arg(sf).arg(ef),
		QMessageBox::Yes | QMessageBox::No);
	if (ret != QMessageBox::Yes) return;

	setStatus("Baking...");
	m_engine.bakeToDaz(sf, ef);
	setStatus(QString("Baked %1 frames to timeline").arg(ef - sf + 1));
}

void AnimLayerPane::onExitEditMode()
{
	if (!m_engine.isInEditMode()) return;

	m_engine.exitEditMode();
	m_editBanner->hide();
	m_engine.setLastFrame(-1);

	refreshLayerDisplay();
	applyCurrentBlend(false);

	// Safety net: DAZ's deferred reset cascade from clearAllTimelineKeys
	// can fire AFTER our applyToScene returns and overwrite bone values
	// back to rest. A delayed re-apply catches any that snuck through.
	QTimer::singleShot(150, this, SLOT(onDelayedReapplyBlend()));

	setStatus("Exited edit mode");
}

void AnimLayerPane::onDelayedReapplyBlend()
{
	if (!m_engine.isFigureValid()) return;
	if (m_engine.isInEditMode()) return;  // user already re-entered edit
	// Force a full re-write — the engine's exitEditMode already cleared
	// m_lastApplied, but be defensive in case anything refilled it.
	m_engine.setLastFrame(-1);
	applyCurrentBlend(false);
}

// ─── Layer row management ───────────────────────────────────────────────────

void AnimLayerPane::rebuildLayerRows()
{
	// Delete existing row widgets
	for (int i = 0; i < m_layerRows.size(); i++) {
		m_layerLayout->removeWidget(m_layerRows[i]);
		delete m_layerRows[i];
	}
	m_layerRows.clear();

	// Create new rows (top of stack = highest priority = last index, displayed first)
	for (int i = m_engine.layerCount() - 1; i >= 0; i--) {
		LayerRowWidget* row = new LayerRowWidget(i, m_scrollContent);

		connect(row, SIGNAL(modeToggled(int)),    this, SLOT(onModeToggled(int)));
		connect(row, SIGNAL(weightChanged(int)),  this, SLOT(onWeightChanged(int)));
		connect(row, SIGNAL(weightDragStart(int)),this, SLOT(onWeightDragStart(int)));
		connect(row, SIGNAL(weightDragEnd(int)),  this, SLOT(onWeightDragEnd(int)));
		connect(row, SIGNAL(muteClicked(int)),    this, SLOT(onMuteClicked(int)));
		connect(row, SIGNAL(soloClicked(int)),    this, SLOT(onSoloClicked(int)));
		connect(row, SIGNAL(editClicked(int)),    this, SLOT(onEditClicked(int)));
		connect(row, SIGNAL(lockToggled(int)),    this, SLOT(onLockToggled(int)));
		connect(row, SIGNAL(maskClicked(int)),    this, SLOT(onMaskClicked(int)));
		connect(row, SIGNAL(selectClicked(int)),  this, SLOT(onSelectClicked(int)));
		connect(row, SIGNAL(contextMenuRequested(int, const QPoint&)),
		        this, SLOT(onLayerContextMenu(int, const QPoint&)));
		connect(row, SIGNAL(renameRequested(int, const QString&)),
		        this, SLOT(onLayerRenamed(int, const QString&)));

		// Insert before the stretch at the end
		m_layerLayout->insertWidget(m_layerLayout->count() - 1, row);
		m_layerRows.append(row);
	}

	if (m_timeline) {
		m_timeline->updateGeometry();
		m_timeline->update();
	}

	refreshLayerDisplay();
}

void AnimLayerPane::refreshLayerDisplay()
{
	m_updatingUI = true;

	bool inEdit = m_engine.isInEditMode();
	int editIdx = m_engine.editingLayerIndex();

	// Layer rows are stored in reverse display order (highest index first)
	for (int r = 0; r < m_layerRows.size(); r++) {
		LayerRowWidget* row = m_layerRows[r];
		int engineIdx = row->index();

		if (engineIdx < 0 || engineIdx >= m_engine.layerCount()) {
			row->hide();
			continue;
		}

		const AnimLayer& layer = m_engine.layerAt(engineIdx);

		row->setLayerName(layer.name, engineIdx == m_selectedLayer);
		row->setModeText(layer.mode == Override ? "OVR" : "ADD");
		row->setWeight((int)(layer.weight * 100));
		row->setMuted(layer.muted);
		row->setSoloed(layer.solo);
		row->setLocked(layer.locked);
		row->setEditEnabled(!layer.locked);
		row->setEditActive(inEdit && editIdx == engineIdx);
		row->setKeySummary(layer.keyCount(), layer.frameMin(), layer.frameMax());
		row->setMaskText(maskSummary(layer.maskGroups));

		// Dim other rows when in edit mode
		row->setDimmed(inEdit && editIdx != engineIdx);

		row->show();
	}

	m_updatingUI = false;

	// Sync timeline widget
	if (m_timeline) {
		m_timeline->setSelectedLayer(m_selectedLayer);
		m_timeline->update();
	}
}

void AnimLayerPane::refreshFigureInfo()
{
	if (m_engine.isFigureValid()) {
		QString genStr = m_engine.getGeneration() == BoneGroups::G8 ? "G8" :
		                 m_engine.getGeneration() == BoneGroups::G9 ? "G9" : "??";
		m_figureLabel->setText(QString("<b>%1</b> (%2) | %3 bones | %4 layers")
			.arg(m_engine.getFigureLabel())
			.arg(genStr)
			.arg(m_engine.getBoneCount())
			.arg(m_engine.layerCount()));
	} else {
		m_figureLabel->setText("<b>No figure selected</b>");
	}
}

void AnimLayerPane::applyCurrentBlend(bool suppressJCMs)
{
	if (!m_engine.isFigureValid()) return;
	if (m_engine.layerCount() == 0) return;
	if (m_engine.isInEditMode()) return;

	int frame = m_engine.currentFrame();
	PoseSnapshot blended = m_engine.evaluateAtFrame(frame);
	m_engine.applyToScene(blended, suppressJCMs);
}

void AnimLayerPane::setStatus(const QString& msg)
{
	if (m_statusLabel)
		m_statusLabel->setText(msg);
}

QString AnimLayerPane::maskSummary(const QMap<QString, bool>& mask) const
{
	int enabled = 0;
	int total = 0;
	QMap<QString, bool>::const_iterator it;
	for (it = mask.constBegin(); it != mask.constEnd(); ++it) {
		total++;
		if (it.value()) enabled++;
	}

	if (enabled == total) return "All";
	if (enabled == 0) return "None";

	// List enabled groups
	QStringList names;
	QStringList order = BoneGroups::groupOrder();
	for (int i = 0; i < order.size(); i++) {
		if (mask.value(order[i], false))
			names << BoneGroups::groupLabel(static_cast<BoneGroups::Group>(i));
	}
	return names.join(", ");
}
