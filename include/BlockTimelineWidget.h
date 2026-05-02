#pragma once

#include <QtCore/QObject>
#include <QtGui/QWidget>
#include <QtGui/QPainter>
#include <QtGui/QMouseEvent>
#include <QtGui/QWheelEvent>
#include <QtGui/QKeyEvent>
#include <QtGui/QResizeEvent>
#include <QtGui/QShowEvent>

class AnimBlendEngine;

class BlockTimelineWidget : public QWidget {
	Q_OBJECT
public:
	BlockTimelineWidget(QWidget* parent = NULL);

	void setEngine(const AnimBlendEngine* engine);
	void setCurrentFrame(int frame);
	void setSelectedLayer(int index);
	int  selectedLayer() const;

	// Fit a frame range to the widget width (mirrors DAZ main timeline play range).
	void setFrameRange(int startFrame, int endFrame);

	QSize sizeHint() const;
	QSize minimumSizeHint() const;

signals:
	void layerSelected(int index);
	void layerEditRequested(int index);
	void frameChanged(int frame);

protected:
	void paintEvent(QPaintEvent* event);
	void resizeEvent(QResizeEvent* event);
	void showEvent(QShowEvent* event);
	void mousePressEvent(QMouseEvent* event);
	void mouseDoubleClickEvent(QMouseEvent* event);
	void mouseMoveEvent(QMouseEvent* event);
	void mouseReleaseEvent(QMouseEvent* event);
	void wheelEvent(QWheelEvent* event);
	void keyPressEvent(QKeyEvent* event);

private:
	// Coordinate transforms
	int  frameToX(int frame) const;
	int  xToFrame(int x) const;
	int  trackToY(int trackIndex) const;
	int  yToTrack(int y) const;

	// Hit testing
	int  hitTestBlock(const QPoint& pos) const;
	bool hitTestRuler(const QPoint& pos) const;

	// Paint helpers
	void paintRuler(QPainter& p);
	void paintTracks(QPainter& p);
	void paintPlayhead(QPainter& p);

	// Tick interval helper
	static int niceTickInterval(double framesPerPixel, int targetPixelSpacing);

	// Fit helpers
	void applyFitRange();

	// Data (read-only, not owned)
	const AnimBlendEngine* m_engine;

	// View state
	double m_framesPerPixel;
	int    m_scrollOffsetX;
	int    m_currentFrame;
	int    m_selectedLayer;

	// Fit-to-range (mirrors DAZ play range). Re-applied on resize.
	int    m_fitFrameStart;
	int    m_fitFrameEnd;
	bool   m_hasFitRange;

	// Interaction state
	bool   m_scrubbingRuler;
	bool   m_panning;
	QPoint m_panLastPos;

	// Layout constants
	static const int RULER_HEIGHT  = 24;
	static const int TRACK_HEIGHT  = 28;
	static const int TRACK_PADDING = 2;
};
