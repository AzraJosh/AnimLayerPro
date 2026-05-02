#include "BlockTimelineWidget.h"
#include "AnimBlendEngine.h"
#include "alp_types.h"

#include <QtGui/QPaintEvent>
#include <QtGui/QFontMetrics>

// ---------------------------------------------------------------------------
// Construction
// ---------------------------------------------------------------------------

BlockTimelineWidget::BlockTimelineWidget(QWidget* parent)
	: QWidget(parent)
	, m_engine(NULL)
	, m_framesPerPixel(1.0)
	, m_scrollOffsetX(0)
	, m_currentFrame(0)
	, m_selectedLayer(-1)
	, m_fitFrameStart(0)
	, m_fitFrameEnd(0)
	, m_hasFitRange(false)
	, m_scrubbingRuler(false)
	, m_panning(false)
{
	setFocusPolicy(Qt::ClickFocus);
	setMouseTracking(false);
	setMinimumHeight(RULER_HEIGHT + TRACK_HEIGHT + TRACK_PADDING * 2);
}

// ---------------------------------------------------------------------------
// Public API
// ---------------------------------------------------------------------------

void BlockTimelineWidget::setEngine(const AnimBlendEngine* engine)
{
	m_engine = engine;
	updateGeometry();
	update();
}

void BlockTimelineWidget::setCurrentFrame(int frame)
{
	if (m_currentFrame != frame) {
		m_currentFrame = frame;
		update();
	}
}

void BlockTimelineWidget::setSelectedLayer(int index)
{
	if (m_selectedLayer != index) {
		m_selectedLayer = index;
		update();
	}
}

int BlockTimelineWidget::selectedLayer() const
{
	return m_selectedLayer;
}

void BlockTimelineWidget::setFrameRange(int startFrame, int endFrame)
{
	if (endFrame < startFrame) endFrame = startFrame;
	m_fitFrameStart = startFrame;
	m_fitFrameEnd   = endFrame;
	m_hasFitRange   = true;
	applyFitRange();
	update();
}

void BlockTimelineWidget::applyFitRange()
{
	if (!m_hasFitRange) return;

	const int padPx = 10;
	int usableW = width() - 2 * padPx;
	if (usableW <= 0) return;  // not laid out yet — resizeEvent will retry

	int span = m_fitFrameEnd - m_fitFrameStart;
	if (span <= 0) {
		// Single-frame range: pick a sane default zoom centered on the frame.
		m_framesPerPixel = 1.0;
		m_scrollOffsetX  = (int)(m_fitFrameStart / m_framesPerPixel) - width() / 2;
		if (m_scrollOffsetX < 0) m_scrollOffsetX = 0;
		return;
	}

	m_framesPerPixel = (double)span / (double)usableW;
	if (m_framesPerPixel <= 0.0) m_framesPerPixel = 0.001;

	m_scrollOffsetX = (int)(m_fitFrameStart / m_framesPerPixel) - padPx;
	if (m_scrollOffsetX < 0) m_scrollOffsetX = 0;
}

QSize BlockTimelineWidget::sizeHint() const
{
	int tracks = m_engine ? m_engine->layerCount() : 1;
	int h = RULER_HEIGHT + tracks * (TRACK_HEIGHT + TRACK_PADDING) + TRACK_PADDING;
	return QSize(300, qMax(h, RULER_HEIGHT + TRACK_HEIGHT + TRACK_PADDING * 2));
}

QSize BlockTimelineWidget::minimumSizeHint() const
{
	return QSize(100, RULER_HEIGHT + TRACK_HEIGHT + TRACK_PADDING * 2);
}

// ---------------------------------------------------------------------------
// Coordinate transforms
// ---------------------------------------------------------------------------

int BlockTimelineWidget::frameToX(int frame) const
{
	return (int)(frame / m_framesPerPixel) - m_scrollOffsetX;
}

int BlockTimelineWidget::xToFrame(int x) const
{
	return (int)((x + m_scrollOffsetX) * m_framesPerPixel + 0.5);
}

int BlockTimelineWidget::trackToY(int trackIndex) const
{
	return RULER_HEIGHT + trackIndex * (TRACK_HEIGHT + TRACK_PADDING);
}

int BlockTimelineWidget::yToTrack(int y) const
{
	if (y < RULER_HEIGHT) return -1;
	return (y - RULER_HEIGHT) / (TRACK_HEIGHT + TRACK_PADDING);
}

// ---------------------------------------------------------------------------
// Hit testing
// ---------------------------------------------------------------------------

bool BlockTimelineWidget::hitTestRuler(const QPoint& pos) const
{
	return pos.y() < RULER_HEIGHT;
}

int BlockTimelineWidget::hitTestBlock(const QPoint& pos) const
{
	if (!m_engine) return -1;
	int track = yToTrack(pos.y());
	if (track < 0 || track >= m_engine->layerCount()) return -1;

	// Reverse order: top track = highest index layer
	int engineIndex = m_engine->layerCount() - 1 - track;
	const AnimLayer& layer = m_engine->layerAt(engineIndex);

	if (layer.curves.isEmpty()) return -1;

	int blockLeft  = frameToX(layer.frameMin());
	int blockRight = frameToX(layer.frameMax() + 1);
	if (blockRight - blockLeft < 4) blockRight = blockLeft + 4;

	if (pos.x() >= blockLeft && pos.x() <= blockRight)
		return engineIndex;

	return -1;
}

// ---------------------------------------------------------------------------
// Tick interval helper
// ---------------------------------------------------------------------------

int BlockTimelineWidget::niceTickInterval(double framesPerPixel, int targetPixelSpacing)
{
	double rawInterval = framesPerPixel * targetPixelSpacing;
	static const int niceValues[] = {1, 2, 5, 10, 20, 25, 50, 100, 200, 500, 1000, 2000, 5000};
	for (int i = 0; i < 13; i++) {
		if (niceValues[i] >= rawInterval) return niceValues[i];
	}
	return 5000;
}

// ---------------------------------------------------------------------------
// Paint
// ---------------------------------------------------------------------------

void BlockTimelineWidget::resizeEvent(QResizeEvent* event)
{
	QWidget::resizeEvent(event);
	if (m_hasFitRange) applyFitRange();
}

void BlockTimelineWidget::showEvent(QShowEvent* event)
{
	QWidget::showEvent(event);
	// If the widget was constructed hidden (pane not yet activated), the fit
	// would have been deferred. Apply it now that we have a real width.
	if (m_hasFitRange) applyFitRange();
}

void BlockTimelineWidget::paintEvent(QPaintEvent*)
{
	QPainter p(this);
	p.setRenderHint(QPainter::Antialiasing, false);

	// Background
	p.fillRect(rect(), QColor(40, 40, 45));

	paintRuler(p);
	paintTracks(p);
	paintPlayhead(p);
}

void BlockTimelineWidget::paintRuler(QPainter& p)
{
	// Ruler background
	p.fillRect(0, 0, width(), RULER_HEIGHT, QColor(55, 55, 60));

	int tickInterval = niceTickInterval(m_framesPerPixel, 80);
	int subTicks = (tickInterval >= 10) ? 5 : (tickInterval >= 2 ? tickInterval : 1);

	QFont font = p.font();
	font.setPixelSize(10);
	p.setFont(font);

	// Visible frame range
	int frameStart = xToFrame(0);
	int frameEnd   = xToFrame(width());
	if (frameStart < 0) frameStart = 0;

	// Align to tick interval
	int firstTick = (frameStart / tickInterval) * tickInterval;

	p.setPen(QColor(180, 180, 180));

	for (int f = firstTick; f <= frameEnd; f += tickInterval) {
		int x = frameToX(f);
		if (x < 0 || x > width()) continue;

		// Major tick
		p.drawLine(x, RULER_HEIGHT - 8, x, RULER_HEIGHT);

		// Frame number
		QString label = QString::number(f);
		int textW = p.fontMetrics().width(label);
		p.drawText(x - textW / 2, RULER_HEIGHT - 10, label);

		// Sub-ticks
		if (subTicks > 1) {
			int subInterval = tickInterval / subTicks;
			p.setPen(QColor(100, 100, 105));
			for (int s = 1; s < subTicks; s++) {
				int sf = f + s * subInterval;
				int sx = frameToX(sf);
				if (sx >= 0 && sx <= width())
					p.drawLine(sx, RULER_HEIGHT - 4, sx, RULER_HEIGHT);
			}
			p.setPen(QColor(180, 180, 180));
		}
	}

	// Bottom line
	p.setPen(QColor(80, 80, 85));
	p.drawLine(0, RULER_HEIGHT - 1, width(), RULER_HEIGHT - 1);
}

void BlockTimelineWidget::paintTracks(QPainter& p)
{
	if (!m_engine) return;

	int count = m_engine->layerCount();
	if (count == 0) return;

	QFont nameFont = p.font();
	nameFont.setPixelSize(11);
	QFont badgeFont = nameFont;
	badgeFont.setPixelSize(9);
	badgeFont.setBold(true);

	for (int t = 0; t < count; t++) {
		int engineIndex = count - 1 - t;
		const AnimLayer& layer = m_engine->layerAt(engineIndex);

		int trackY = trackToY(t);

		// Track background
		QColor bgColor = (t % 2 == 0) ? QColor(50, 50, 55) : QColor(45, 45, 50);
		if (engineIndex == m_selectedLayer)
			bgColor = QColor(60, 60, 75);
		p.fillRect(0, trackY, width(), TRACK_HEIGHT, bgColor);

		// Skip block drawing if layer has no keys
		if (layer.curves.isEmpty()) {
			// Draw layer name on the left edge even with no block
			p.setFont(nameFont);
			p.setPen(QColor(120, 120, 125));
			p.drawText(6, trackY + 2, 200, TRACK_HEIGHT - 4,
				Qt::AlignVCenter | Qt::AlignLeft,
				layer.name + (layer.locked ? QString(" L") : QString()));
			continue;
		}

		int blockLeft  = frameToX(layer.frameMin());
		int blockRight = frameToX(layer.frameMax() + 1);
		int blockWidth = blockRight - blockLeft;
		if (blockWidth < 4) {
			blockRight = blockLeft + 4;
			blockWidth = 4;
		}

		// Block color
		QColor blockColor;
		if (layer.mode == Override)
			blockColor = QColor(180, 100, 50);   // warm orange
		else
			blockColor = QColor(70, 130, 180);    // steel blue

		// Visual state
		if (layer.muted) {
			blockColor.setAlpha(80);
		} else if (layer.solo) {
			blockColor = blockColor.lighter(130);
		}

		// Dim non-editing layers during edit mode
		if (m_engine->isInEditMode() && m_engine->editingLayerIndex() != engineIndex) {
			blockColor.setAlpha(qMin(blockColor.alpha(), 60));
		}

		// Draw block
		p.setRenderHint(QPainter::Antialiasing, true);
		p.setBrush(blockColor);
		p.setPen(QPen(blockColor.darker(140), 1));
		p.drawRoundedRect(blockLeft, trackY + 2, blockWidth, TRACK_HEIGHT - 4, 3, 3);
		p.setRenderHint(QPainter::Antialiasing, false);

		// Text inside block (only if wide enough)
		int textAlpha = layer.muted ? 100 : 220;

		// Mode badge
		if (blockWidth > 40) {
			p.setFont(badgeFont);
			p.setPen(QColor(255, 255, 255, textAlpha));
			QString badge = (layer.mode == Override) ? "OVR" : "ADD";
			p.drawText(blockLeft + 4, trackY + 2, 28, TRACK_HEIGHT - 4,
				Qt::AlignVCenter | Qt::AlignLeft, badge);
		}

		// Layer name
		if (blockWidth > 80) {
			p.setFont(nameFont);
			p.setPen(QColor(255, 255, 255, textAlpha));
			QString displayName = layer.name;
			if (layer.locked) displayName += " L";
			int nameLeft = blockLeft + 34;
			int nameWidth = blockWidth - 38;
			p.drawText(nameLeft, trackY + 2, nameWidth, TRACK_HEIGHT - 4,
				Qt::AlignVCenter | Qt::AlignLeft, displayName);
		}

		// Weight bar at bottom of block
		if (blockWidth > 20 && layer.weight < 1.0f) {
			int weightWidth = (int)(blockWidth * layer.weight);
			p.fillRect(blockLeft, trackY + TRACK_HEIGHT - 5, weightWidth, 2,
				QColor(255, 255, 255, 120));
		}

		// Diamond key markers — distinct from DAZ's native shield-shaped keys.
		// One diamond per frame that has at least one key on any bone/channel.
		{
			QList<int> keyFrames = layer.keyedFrames();
			int diamondCenterY = trackY + TRACK_HEIGHT / 2;
			int halfW = 4;  // diamond half-width (8px wide total)
			int halfH = 5;  // half-height (10px tall, slightly taller than wide)

			QColor diamondFill   = layer.muted ? QColor(220, 220, 220, 100)
			                                   : QColor(245, 245, 245, 240);
			QColor diamondStroke = QColor(20, 20, 20, layer.muted ? 120 : 220);
			QColor diamondHotFill = QColor(255, 220, 60);   // playhead-on-key

			p.setRenderHint(QPainter::Antialiasing, true);
			for (int i = 0; i < keyFrames.size(); i++) {
				int kf = keyFrames[i];
				int kx = frameToX(kf);
				if (kx < blockLeft - halfW - 1 || kx > blockRight + halfW + 1) continue;
				if (kx < 0 || kx > width()) continue;

				QPolygon dia;
				dia << QPoint(kx,         diamondCenterY - halfH)
				    << QPoint(kx + halfW, diamondCenterY)
				    << QPoint(kx,         diamondCenterY + halfH)
				    << QPoint(kx - halfW, diamondCenterY);

				bool hot = (kf == m_currentFrame);
				p.setBrush(hot ? diamondHotFill : diamondFill);
				p.setPen(QPen(diamondStroke, 1));
				p.drawPolygon(dia);
			}
			p.setRenderHint(QPainter::Antialiasing, false);
		}

		// Edit mode highlight border
		if (m_engine->isInEditMode() && m_engine->editingLayerIndex() == engineIndex) {
			p.setPen(QPen(QColor(255, 200, 60), 2));
			p.setBrush(Qt::NoBrush);
			p.drawRoundedRect(blockLeft, trackY + 2, blockWidth, TRACK_HEIGHT - 4, 3, 3);
		}
	}
}

void BlockTimelineWidget::paintPlayhead(QPainter& p)
{
	int x = frameToX(m_currentFrame);
	if (x < 0 || x > width()) return;

	// Vertical line
	p.setPen(QPen(QColor(255, 80, 80), 1));
	p.drawLine(x, 0, x, height());

	// Triangle at top
	p.setRenderHint(QPainter::Antialiasing, true);
	QPolygon tri;
	tri << QPoint(x - 4, 0) << QPoint(x + 4, 0) << QPoint(x, 6);
	p.setBrush(QColor(255, 80, 80));
	p.setPen(Qt::NoPen);
	p.drawPolygon(tri);
	p.setRenderHint(QPainter::Antialiasing, false);
}

// ---------------------------------------------------------------------------
// Mouse events
// ---------------------------------------------------------------------------

void BlockTimelineWidget::mousePressEvent(QMouseEvent* event)
{
	setFocus();

	if (event->button() == Qt::LeftButton) {
		if (hitTestRuler(event->pos())) {
			// Ruler scrub
			m_scrubbingRuler = true;
			int frame = xToFrame(event->pos().x());
			if (frame < 0) frame = 0;
			emit frameChanged(frame);
			return;
		}

		int hit = hitTestBlock(event->pos());
		if (hit >= 0) {
			m_selectedLayer = hit;
			emit layerSelected(hit);
			update();
			return;
		}
	}
	else if (event->button() == Qt::MidButton) {
		m_panning = true;
		m_panLastPos = event->pos();
		setCursor(Qt::ClosedHandCursor);
		return;
	}

	QWidget::mousePressEvent(event);
}

void BlockTimelineWidget::mouseDoubleClickEvent(QMouseEvent* event)
{
	if (event->button() == Qt::LeftButton) {
		int hit = hitTestBlock(event->pos());
		if (hit >= 0) {
			emit layerEditRequested(hit);
			return;
		}
	}
	QWidget::mouseDoubleClickEvent(event);
}

void BlockTimelineWidget::mouseMoveEvent(QMouseEvent* event)
{
	if (m_scrubbingRuler) {
		int frame = xToFrame(event->pos().x());
		if (frame < 0) frame = 0;
		emit frameChanged(frame);
		return;
	}

	if (m_panning) {
		int dx = event->pos().x() - m_panLastPos.x();
		m_scrollOffsetX -= dx;
		if (m_scrollOffsetX < 0) m_scrollOffsetX = 0;
		m_panLastPos = event->pos();
		m_hasFitRange = false;  // user took control — stop auto-fitting on resize
		update();
		return;
	}

	QWidget::mouseMoveEvent(event);
}

void BlockTimelineWidget::mouseReleaseEvent(QMouseEvent* event)
{
	if (m_scrubbingRuler && event->button() == Qt::LeftButton) {
		m_scrubbingRuler = false;
		return;
	}

	if (m_panning && event->button() == Qt::MidButton) {
		m_panning = false;
		setCursor(Qt::ArrowCursor);
		return;
	}

	QWidget::mouseReleaseEvent(event);
}

// ---------------------------------------------------------------------------
// Wheel (zoom)
// ---------------------------------------------------------------------------

void BlockTimelineWidget::wheelEvent(QWheelEvent* event)
{
	// Zoom around mouse X position
	int mouseFrame = xToFrame(event->pos().x());

	double delta = event->delta() / 120.0;
	double factor = 1.0 + delta * 0.15;
	double newFPP = m_framesPerPixel / factor;  // divide: scroll-up = zoom in = fewer frames per pixel

	// Clamp
	if (newFPP < 0.01) newFPP = 0.01;
	if (newFPP > 10.0) newFPP = 10.0;

	m_framesPerPixel = newFPP;

	// Adjust scroll so frame under mouse stays fixed
	m_scrollOffsetX = (int)(mouseFrame / m_framesPerPixel) - event->pos().x();
	if (m_scrollOffsetX < 0) m_scrollOffsetX = 0;

	m_hasFitRange = false;  // user zoomed manually — stop auto-fitting on resize
	update();
}

// ---------------------------------------------------------------------------
// Keyboard
// ---------------------------------------------------------------------------

void BlockTimelineWidget::keyPressEvent(QKeyEvent* event)
{
	switch (event->key()) {
	case Qt::Key_Left:
		if (m_currentFrame > 0)
			emit frameChanged(m_currentFrame - 1);
		break;
	case Qt::Key_Right:
		emit frameChanged(m_currentFrame + 1);
		break;
	case Qt::Key_Plus:
	case Qt::Key_Equal:
		m_framesPerPixel = qMax(0.01, m_framesPerPixel * 0.8);
		m_hasFitRange = false;
		update();
		break;
	case Qt::Key_Minus:
		m_framesPerPixel = qMin(10.0, m_framesPerPixel * 1.25);
		m_hasFitRange = false;
		update();
		break;
	case Qt::Key_Home:
		m_scrollOffsetX = 0;
		m_hasFitRange = false;
		update();
		break;
	case Qt::Key_F:
		// Fit all layers
		if (m_engine && m_engine->layerCount() > 0) {
			m_hasFitRange = false;
			int globalMin = INT_MAX, globalMax = INT_MIN;
			for (int i = 0; i < m_engine->layerCount(); i++) {
				const AnimLayer& layer = m_engine->layerAt(i);
				if (layer.curves.isEmpty()) continue;
				int mn = layer.frameMin();
				int mx = layer.frameMax();
				if (mn < globalMin) globalMin = mn;
				if (mx > globalMax) globalMax = mx;
			}
			if (globalMin < globalMax) {
				int range = globalMax - globalMin + 2;  // +2 for padding
				m_framesPerPixel = (double)range / (double)qMax(width() - 20, 100);
				if (m_framesPerPixel < 0.1)  m_framesPerPixel = 0.1;
				if (m_framesPerPixel > 10.0) m_framesPerPixel = 10.0;
				m_scrollOffsetX = (int)(globalMin / m_framesPerPixel) - 10;
				if (m_scrollOffsetX < 0) m_scrollOffsetX = 0;
			}
			update();
		}
		break;
	default:
		QWidget::keyPressEvent(event);
		return;
	}
}
