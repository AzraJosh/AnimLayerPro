#include "LayerRowWidget.h"

#include <QtGui/QVBoxLayout>
#include <QtGui/QHBoxLayout>
#include <QtGui/QFrame>
#include <QtCore/QEvent>
#include <dzintslider.h>

LayerRowWidget::LayerRowWidget(int index, QWidget* parent)
	: QWidget(parent)
	, m_index(index)
	, m_modeBtn(NULL)
	, m_nameEdit(NULL)
	, m_lockIcon(NULL)
	, m_weightSlider(NULL)
	, m_muteBtn(NULL)
	, m_soloBtn(NULL)
	, m_editBtn(NULL)
	, m_maskBtn(NULL)
	, m_keySummary(NULL)
{
	// Required so background-color from setStyleSheet actually paints on this QWidget.
	setObjectName("alpLayerRow");
	setAttribute(Qt::WA_StyledBackground, true);
	buildUI();
}

void LayerRowWidget::buildUI()
{
	QVBoxLayout* rowLayout = new QVBoxLayout(this);
	rowLayout->setSpacing(2);
	rowLayout->setMargin(4);

	// --- Top row: mode badge, name, lock, weight slider ---
	QHBoxLayout* topRow = new QHBoxLayout();
	topRow->setSpacing(4);

	m_modeBtn = new QPushButton("ADD", this);
	m_modeBtn->setFixedWidth(42);
	m_modeBtn->setToolTip("Click to toggle Additive/Override");
	connect(m_modeBtn, SIGNAL(clicked()), this, SLOT(onModeBtn()));
	topRow->addWidget(m_modeBtn);

	// Frameless read-only line edit — looks like a label, but double-click activates rename.
	m_nameEdit = new QLineEdit("Layer", this);
	m_nameEdit->setReadOnly(true);
	m_nameEdit->setFrame(false);
	m_nameEdit->setStyleSheet(
		"QLineEdit { background: transparent; border: none; padding: 0px; }"
		"QLineEdit:!read-only { background: #2A2A2A; border: 1px solid #5A5A5A; padding: 0px; }");
	m_nameEdit->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
	m_nameEdit->setToolTip("Double-click to rename");
	m_nameEdit->installEventFilter(this);
	connect(m_nameEdit, SIGNAL(editingFinished()), this, SLOT(onNameEditFinished()));
	topRow->addWidget(m_nameEdit);

	m_lockIcon = new QLabel("", this);
	m_lockIcon->setFixedWidth(16);
	m_lockIcon->setCursor(Qt::PointingHandCursor);
	topRow->addWidget(m_lockIcon);

	m_weightSlider = new DzIntSlider(this, "Weight");
	m_weightSlider->setMin(0);
	m_weightSlider->setMax(100);
	m_weightSlider->setValue(100);
	m_weightSlider->setDisplayAsPercent(true);
	m_weightSlider->setClamped(true);
	m_weightSlider->setShowLabel(false);
	m_weightSlider->setFixedWidth(100);
	connect(m_weightSlider, SIGNAL(valueChanged(int)), this, SLOT(onWeightChanged(int)));
	connect(m_weightSlider, SIGNAL(editStart()), this, SLOT(onWeightEditStart()));
	connect(m_weightSlider, SIGNAL(editEnd()), this, SLOT(onWeightEditEnd()));
	topRow->addWidget(m_weightSlider);

	rowLayout->addLayout(topRow);

	// --- Bottom row: Mute, Solo, Edit, Mask, key summary ---
	QHBoxLayout* bottomRow = new QHBoxLayout();
	bottomRow->setSpacing(4);

	// Visibility toggle — Photoshop-style eye. "●" = visible, blank = hidden (muted).
	m_muteBtn = new QPushButton(QString::fromUtf8("\xE2\x97\x8F"), this);  // ● U+25CF
	m_muteBtn->setFixedWidth(24);
	m_muteBtn->setCheckable(true);
	m_muteBtn->setToolTip("Hide layer");
	connect(m_muteBtn, SIGNAL(clicked()), this, SLOT(onMuteBtn()));
	bottomRow->addWidget(m_muteBtn);

	m_soloBtn = new QPushButton("S", this);
	m_soloBtn->setFixedWidth(24);
	m_soloBtn->setCheckable(true);
	m_soloBtn->setToolTip("Solo");
	connect(m_soloBtn, SIGNAL(clicked()), this, SLOT(onSoloBtn()));
	bottomRow->addWidget(m_soloBtn);

	m_editBtn = new QPushButton("Edit", this);
	m_editBtn->setFixedWidth(40);
	m_editBtn->setCheckable(true);
	m_editBtn->setToolTip("Edit layer keys in DAZ timeline");
	connect(m_editBtn, SIGNAL(clicked()), this, SLOT(onEditBtn()));
	bottomRow->addWidget(m_editBtn);

	m_maskBtn = new QPushButton("Mask: All", this);
	m_maskBtn->setToolTip("Body part mask");
	connect(m_maskBtn, SIGNAL(clicked()), this, SLOT(onMaskBtn()));
	bottomRow->addWidget(m_maskBtn);

	m_keySummary = new QLabel("", this);
	m_keySummary->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
	bottomRow->addWidget(m_keySummary);

	rowLayout->addLayout(bottomRow);

	// Bottom separator
	QFrame* sep = new QFrame(this);
	sep->setFrameShape(QFrame::HLine);
	sep->setFrameShadow(QFrame::Sunken);
	rowLayout->addWidget(sep);

	setLayout(rowLayout);
}

// ─── Setters ────────────────────────────────────────────────────────────────

void LayerRowWidget::setLayerName(const QString& name, bool selected)
{
	// Avoid clobbering an in-progress edit.
	if (m_nameEdit->isReadOnly())
		m_nameEdit->setText(name);
	m_nameBeforeEdit = name;

	// Photoshop-style row highlight on the active layer.
	if (selected) {
		setStyleSheet(
			"#alpLayerRow { background-color: #3D5A80; border-radius: 2px; }");
		m_nameEdit->setStyleSheet(
			"QLineEdit { background: transparent; border: none; padding: 0px; color: white; font-weight: bold; }"
			"QLineEdit:!read-only { background: #2A2A2A; border: 1px solid #99B3D6; padding: 0px; color: white; font-weight: bold; }");
	} else {
		setStyleSheet("");
		m_nameEdit->setStyleSheet(
			"QLineEdit { background: transparent; border: none; padding: 0px; }"
			"QLineEdit:!read-only { background: #2A2A2A; border: 1px solid #5A5A5A; padding: 0px; }");
	}
}

void LayerRowWidget::setModeText(const QString& text)
{
	m_modeBtn->setText(text);
}

void LayerRowWidget::setWeight(int percent)
{
	m_weightSlider->setValue(percent);
}

void LayerRowWidget::setMuted(bool m)
{
	m_muteBtn->setChecked(m);
	// Eye visible when layer is visible (not muted); empty when hidden.
	m_muteBtn->setText(m ? QString("") : QString::fromUtf8("\xE2\x97\x8F"));
	m_muteBtn->setToolTip(m ? "Show layer" : "Hide layer");
}

void LayerRowWidget::setSoloed(bool s)
{
	m_soloBtn->setChecked(s);
}

void LayerRowWidget::setLocked(bool l)
{
	m_lockIcon->setText(l ? "L" : "");
	m_lockIcon->setToolTip(l ? "Locked - click to unlock" : "");
}

void LayerRowWidget::setEditEnabled(bool enabled)
{
	m_editBtn->setEnabled(enabled);
}

void LayerRowWidget::setEditActive(bool active)
{
	m_editBtn->setChecked(active);
}

void LayerRowWidget::setKeySummary(int keyCount, int frameMin, int frameMax)
{
	if (keyCount == 0)
		m_keySummary->setText("empty");
	else
		m_keySummary->setText(QString("%1 keys, f%2-%3")
			.arg(keyCount).arg(frameMin).arg(frameMax));
}

void LayerRowWidget::setMaskText(const QString& text)
{
	m_maskBtn->setText(QString("Mask: %1").arg(text));
}

void LayerRowWidget::setDimmed(bool dim)
{
	setEnabled(!dim);
}

int LayerRowWidget::weightValue() const
{
	return m_weightSlider->getValue();
}

void LayerRowWidget::beginRename()
{
	if (!m_nameEdit || !m_nameEdit->isReadOnly()) return;
	m_nameBeforeEdit = m_nameEdit->text();
	m_nameEdit->setReadOnly(false);
	m_nameEdit->setFocus();
	m_nameEdit->selectAll();
}

// ─── Slots (forward to pane via signals with index) ─────────────────────────

void LayerRowWidget::onModeBtn()    { emit modeToggled(m_index); }
void LayerRowWidget::onMuteBtn()    { emit muteClicked(m_index); }
void LayerRowWidget::onSoloBtn()    { emit soloClicked(m_index); }
void LayerRowWidget::onEditBtn()    { emit editClicked(m_index); }
void LayerRowWidget::onLockBtn()    { emit lockToggled(m_index); }
void LayerRowWidget::onMaskBtn()    { emit maskClicked(m_index); }

void LayerRowWidget::onNameEditFinished()
{
	if (!m_nameEdit) return;

	QString newName = m_nameEdit->text().trimmed();
	m_nameEdit->setReadOnly(true);
	m_nameEdit->deselect();

	if (newName.isEmpty()) {
		// Revert to previous name on empty input.
		m_nameEdit->setText(m_nameBeforeEdit);
		return;
	}
	if (newName != m_nameBeforeEdit)
		emit renameRequested(m_index, newName);
}

void LayerRowWidget::onWeightChanged(int val)
{
	Q_UNUSED(val);
	emit weightChanged(m_index);
}

void LayerRowWidget::onWeightEditStart()
{
	emit weightDragStart(m_index);
}

void LayerRowWidget::onWeightEditEnd()
{
	emit weightDragEnd(m_index);
}

void LayerRowWidget::contextMenuEvent(QContextMenuEvent* event)
{
	emit contextMenuRequested(m_index, event->globalPos());
	event->accept();
}

void LayerRowWidget::mousePressEvent(QMouseEvent* event)
{
	// Single-click anywhere on the row (outside controls) selects the layer.
	if (event->button() == Qt::LeftButton)
		emit selectClicked(m_index);
	QWidget::mousePressEvent(event);
}

bool LayerRowWidget::eventFilter(QObject* obj, QEvent* event)
{
	// Double-click on the (read-only) name field activates rename.
	if (obj == m_nameEdit && event->type() == QEvent::MouseButtonDblClick) {
		if (m_nameEdit->isReadOnly()) {
			m_nameBeforeEdit = m_nameEdit->text();
			m_nameEdit->setReadOnly(false);
			m_nameEdit->setFocus();
			m_nameEdit->selectAll();
			return true;  // consume — don't propagate to row-select etc.
		}
	}
	// While read-only, treat single-click on the name field as a row-select
	// (don't let QLineEdit eat the click without notifying us).
	if (obj == m_nameEdit && event->type() == QEvent::MouseButtonPress && m_nameEdit->isReadOnly()) {
		emit selectClicked(m_index);
		return true;
	}
	return QWidget::eventFilter(obj, event);
}
