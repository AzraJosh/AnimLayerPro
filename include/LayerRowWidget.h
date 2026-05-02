#pragma once

#include <QtGui/QWidget>
#include <QtGui/QPushButton>
#include <QtGui/QLabel>
#include <QtGui/QLineEdit>
#include <QtGui/QContextMenuEvent>
#include <QtGui/QMouseEvent>

class DzIntSlider;

class LayerRowWidget : public QWidget {
	Q_OBJECT
public:
	LayerRowWidget(int index, QWidget* parent = NULL);

	void setLayerName(const QString& name, bool selected);
	void setModeText(const QString& text);
	void setWeight(int percent);
	void setMuted(bool m);
	void setSoloed(bool s);
	void setLocked(bool l);
	void setEditEnabled(bool enabled);
	void setEditActive(bool active);
	void setKeySummary(int keyCount, int frameMin, int frameMax);
	void setMaskText(const QString& text);
	void setDimmed(bool dim);

	int  index() const { return m_index; }
	int  weightValue() const;

	// Programmatically start an inline rename (same path as double-clicking the name).
	void beginRename();

signals:
	void modeToggled(int index);
	void weightChanged(int index);
	void weightDragStart(int index);
	void weightDragEnd(int index);
	void muteClicked(int index);
	void soloClicked(int index);
	void editClicked(int index);
	void lockToggled(int index);
	void maskClicked(int index);
	void selectClicked(int index);
	void contextMenuRequested(int index, const QPoint& globalPos);
	void renameRequested(int index, const QString& newName);

protected:
	void contextMenuEvent(QContextMenuEvent* event);
	void mousePressEvent(QMouseEvent* event);
	bool eventFilter(QObject* obj, QEvent* event);

private slots:
	void onModeBtn();
	void onWeightChanged(int val);
	void onWeightEditStart();
	void onWeightEditEnd();
	void onMuteBtn();
	void onSoloBtn();
	void onEditBtn();
	void onLockBtn();
	void onMaskBtn();
	void onNameEditFinished();

private:
	void buildUI();

	int           m_index;
	QPushButton*  m_modeBtn;
	QLineEdit*    m_nameEdit;       // frameless read-only by default; double-click to rename
	QString       m_nameBeforeEdit; // for change detection
	QLabel*       m_lockIcon;
	DzIntSlider*  m_weightSlider;
	QPushButton*  m_muteBtn;
	QPushButton*  m_soloBtn;
	QPushButton*  m_editBtn;
	QPushButton*  m_maskBtn;
	QLabel*       m_keySummary;
};
