#ifndef VIDEOCONTROLPANEL_H
#define VIDEOCONTROLPANEL_H

#include <QElapsedTimer>
#include <QWidget>
#include <QTimer>
#include "ui_VideoControlPanel.h"

class VideoControlPanel : public QWidget
{
    Q_OBJECT

public:
    explicit VideoControlPanel(QWidget *parent = nullptr);
    void SetMaxVolume(int maximum);
    void SetVolume(int value);
    void ShowVolumeFeedback();
    bool IsVolumePopupVisible() const;
    Ui::VideoControlPanel ui_;

signals:
    void VolumeChanged(int value);
    void VolumePopupClosed();

protected:
    bool eventFilter(QObject *object, QEvent *event) override;
    void hideEvent(QHideEvent *event) override;

private:
    void UpdateVolumeDisplay(int value);
    void ToggleVolumePopup();
    void ShowVolumePopup(bool feedbackOnly);
    QTimer feedbackTimer_;
    QFrame *volumePopup_;
    QSlider *volumeSlider_;
    QLabel *volumeLabel_;
    QElapsedTimer volumeClick_;
    int wheelDelta_ = 0;
};

#endif // VIDEOCONTROLPANEL_H
