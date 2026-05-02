#pragma once

#include <QtCore/QObject>
#include <dzpane.h>
#include <dzgeneraldefs.h>

#include "AnimBlendEngine.h"

class QLabel;
class QWidget;
class QVBoxLayout;
class QScrollArea;
class QPushButton;
class QSpinBox;
class DzNode;
class DzTimeRange;
class LayerRowWidget;
class BlockTimelineWidget;

class AnimLayerPane : public DzPane {
	Q_OBJECT
public:
	AnimLayerPane();
	~AnimLayerPane();

private slots:
	void onSceneSelectionChanged();
	void onTimeChanged(DzTime time);
	void onPlayRangeChanged(const DzTimeRange& range);
	void onAnimRangeChanged(const DzTimeRange& range);

	// Editable timeline info fields
	void onRangeStartEdited();
	void onRangeEndEdited();
	void onTotalEdited();
	void onFrameEdited();
	void onFpsEdited();

	// Layer row signals
	void onModeToggled(int index);
	void onWeightChanged(int index);
	void onWeightDragStart(int index);
	void onWeightDragEnd(int index);
	void onMuteClicked(int index);
	void onSoloClicked(int index);
	void onEditClicked(int index);
	void onLockToggled(int index);
	void onMaskClicked(int index);
	void onSelectClicked(int index);

	// Timeline widget
	void onTimelineFrameChanged(int frame);

	// Safety-net re-apply (deferred via QTimer to outrun DAZ's reset cascade)
	void onDelayedReapplyBlend();

	// Bottom buttons
	void onAddLayer();
	void onMoveUp();
	void onMoveDown();
	void onDelete();
	void onRename();
	void onBake();
	void onExitEditMode();

	// Layer row right-click menu
	void onLayerContextMenu(int index, const QPoint& globalPos);
	void onLayerRenamed(int index, const QString& newName);

private:
	void buildUI();
	void bindToFigure();
	void rebuildLayerRows();
	void refreshLayerDisplay();
	void refreshFigureInfo();
	void applyCurrentBlend(bool suppressJCMs);
	void setStatus(const QString& msg);
	void refreshTimelineInfo();
	QString maskSummary(const QMap<QString, bool>& mask) const;

	AnimBlendEngine   m_engine;
	int               m_selectedLayer;
	bool              m_updatingUI;
	bool              m_isDragging;

	// Scrub detection
	qint64            m_lastScrubTime;
	bool              m_scrubbing;

	// UI widgets
	QLabel*           m_figureLabel;
	QLabel*           m_statusLabel;

	// Timeline info row (editable)
	QSpinBox*         m_rangeStartSpin;
	QSpinBox*         m_rangeEndSpin;
	QSpinBox*         m_totalSpin;
	QSpinBox*         m_frameSpin;
	QSpinBox*         m_fpsSpin;

	// Edit mode banner
	QWidget*          m_editBanner;
	QLabel*           m_editBannerLabel;
	QPushButton*      m_exitEditBtn;

	// Block timeline
	BlockTimelineWidget* m_timeline;

	// Layer list
	QScrollArea*      m_scrollArea;
	QWidget*          m_scrollContent;
	QVBoxLayout*      m_layerLayout;
	QList<LayerRowWidget*> m_layerRows;

	// Bottom buttons
	QPushButton*      m_addBtn;
	QPushButton*      m_bakeBtn;
};
