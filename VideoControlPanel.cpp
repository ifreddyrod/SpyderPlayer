#include "VideoControlPanel.h"

#include <QApplication>
#include <QMouseEvent>
#include <QScreen>
#include <QShortcut>
#include <QSignalBlocker>
#include <QWheelEvent>

VideoControlPanel::VideoControlPanel(QWidget *parent) : QWidget(parent)
{
    ui_.setupUi(this);
    setWindowFlags(Qt::Tool | Qt::FramelessWindowHint);
    setAttribute(Qt::WA_TranslucentBackground);

    // A popup can extend beyond the masked fullscreen controls window.
    volumePopup_ = new QFrame(this, Qt::Popup | Qt::FramelessWindowHint);
    volumePopup_->setAttribute(Qt::WA_TranslucentBackground);
    auto *popupLayout = new QVBoxLayout(volumePopup_);
    popupLayout->setContentsMargins(0, 0, 0, 0);
    auto *card = new QFrame(volumePopup_);
    card->setObjectName("volumeCard");
    popupLayout->addWidget(card);
    volumePopup_->setStyleSheet(R"(
        QFrame#volumeCard { background: #101010; border: 1px solid #777; border-radius: 11px; }
        QLabel, QSlider { background: transparent; color: white; border: none; }
        QSlider::groove:vertical { width: 3px; background: #545454; }
        QSlider::handle:vertical { height: 12px; margin: 0 -5px; border-radius: 6px; }
    )");
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(6, 8, 6, 10);
    layout->setSpacing(6);
    volumeLabel_ = new QLabel(card);
    volumeLabel_->setAlignment(Qt::AlignCenter);
    volumeLabel_->setMinimumWidth(volumeLabel_->fontMetrics().horizontalAdvance("200%") + 8);
    volumeSlider_ = new QSlider(Qt::Vertical, card);
    volumeSlider_->setAccessibleName(tr("Volume"));
    volumeSlider_->setRange(0, 100);
    volumeSlider_->setMinimumSize(34, 104);
    layout->addWidget(volumeLabel_);
    layout->addWidget(volumeSlider_);
    SetVolume(100);

    connect(volumeSlider_, &QSlider::valueChanged, this, [this](int value) {
        UpdateVolumeDisplay(value);
        emit VolumeChanged(value);
    });
    connect(ui_.Volume_button, &QPushButton::clicked, this, &VideoControlPanel::ToggleVolumePopup);
    auto *escape = new QShortcut(QKeySequence(Qt::Key_Escape), volumePopup_);
    connect(escape, &QShortcut::activated, volumePopup_, &QWidget::hide);
    feedbackTimer_.setSingleShot(true);
    feedbackTimer_.setInterval(1500);
    connect(&feedbackTimer_, &QTimer::timeout, volumePopup_, &QWidget::hide);
    volumePopup_->installEventFilter(this);
    ui_.Volume_button->installEventFilter(this);
}

void VideoControlPanel::SetMaxVolume(int maximum)
{
    const QSignalBlocker blocker(volumeSlider_);
    volumeSlider_->setMaximum(maximum);
    UpdateVolumeDisplay(volumeSlider_->value());
}

void VideoControlPanel::SetVolume(int value)
{
    // Synchronizing the two panels must not send another command to the player.
    const QSignalBlocker blocker(volumeSlider_);
    volumeSlider_->setValue(value);
    UpdateVolumeDisplay(volumeSlider_->value());
}

void VideoControlPanel::UpdateVolumeDisplay(int value)
{
    volumeLabel_->setText(QString::number(value) + "%");
    const QString color = value > 150 ? "#ff6363" : value > 100 ? "#ffda44" : "#ffffff";
    const QString labelStyle = QString("color: %1;").arg(color);
    if (volumeLabel_->styleSheet() == labelStyle)
        return;

    volumeLabel_->setStyleSheet(labelStyle);
    volumeSlider_->setStyleSheet(QString(
        "QSlider::add-page:vertical, QSlider::handle:vertical { background: %1; }").arg(color));
}

bool VideoControlPanel::IsVolumePopupVisible() const
{
    return volumePopup_->isVisible();
}

void VideoControlPanel::ShowVolumeFeedback()
{
    if (!isVisible())
        return;
    if (!IsVolumePopupVisible())
        ShowVolumePopup(true);
    if (volumePopup_->windowType() == Qt::Tool)
        feedbackTimer_.start();
}

void VideoControlPanel::ToggleVolumePopup()
{
    if (IsVolumePopupVisible() && !feedbackTimer_.isActive())
    {
        volumePopup_->hide();
        return;
    }
    ShowVolumePopup(false);
}

void VideoControlPanel::ShowVolumePopup(bool feedbackOnly)
{
    // A Qt::Popup grabs the keyboard, so use a passive tool for repeated hotkeys.
    const Qt::WindowFlags flags = feedbackOnly
        ? Qt::Tool | Qt::WindowDoesNotAcceptFocus | Qt::WindowTransparentForInput
        : Qt::WindowFlags(Qt::Popup);
    volumePopup_->setWindowFlags(flags | Qt::FramelessWindowHint);
    volumePopup_->setAttribute(Qt::WA_ShowWithoutActivating, feedbackOnly);
    auto *button = ui_.Volume_button;
    const QRect anchor(button->mapToGlobal(QPoint()), button->size());
    const QRect screen = button->screen()->availableGeometry();
    volumePopup_->adjustSize();
    const int width = volumePopup_->width();
    const int height = volumePopup_->height();
    const int x = anchor.center().x() - width / 2;
    int y = ui_.Control_frame->mapToGlobal(QPoint()).y() - height - 6;
    if (y < screen.top())
        y = anchor.bottom() + 6;
    volumePopup_->move(qBound(screen.left(), x, screen.right() - width + 1),
                       qBound(screen.top(), y, screen.bottom() - height + 1));
    volumePopup_->show();
    volumePopup_->raise();
    if (!feedbackOnly)
    {
        volumeClick_.start();
        volumeSlider_->setFocus();
    }
}

bool VideoControlPanel::eventFilter(QObject *object, QEvent *event)
{
    if (event->type() == QEvent::Wheel)
    {
        auto *wheel = static_cast<QWheelEvent *>(event);
        auto *button = ui_.Volume_button;
        if (object != button && !button->rect().contains(button->mapFromGlobal(wheel->globalPosition().toPoint())))
            return QWidget::eventFilter(object, event);
        wheelDelta_ += wheel->angleDelta().y();
        const int steps = wheelDelta_ / 120;
        wheelDelta_ %= 120;
        volumeSlider_->setValue(volumeSlider_->value() + steps * 5);
        wheel->accept();
        return true;
    }
    if (object == volumePopup_)
    {
        if (event->type() == QEvent::Hide)
        {
            feedbackTimer_.stop();
            if (volumePopup_->windowType() == Qt::Popup)
                emit VolumePopupClosed();
        }
        if (event->type() == QEvent::MouseButtonPress || event->type() == QEvent::MouseButtonDblClick)
        {
            // Qt sends the second click to the open popup, even over its button.
            auto *mouse = static_cast<QMouseEvent *>(event);
            auto *button = ui_.Volume_button;
            if (mouse->button() == Qt::LeftButton &&
                button->rect().contains(button->mapFromGlobal(mouse->globalPosition().toPoint())))
            {
                volumePopup_->setAttribute(Qt::WA_NoMouseReplay);
                if (volumeClick_.elapsed() <= QApplication::doubleClickInterval())
                    volumeSlider_->setValue(100);
                volumePopup_->hide();
                return true;
            }
        }
    }
    return QWidget::eventFilter(object, event);
}

void VideoControlPanel::hideEvent(QHideEvent *event)
{
    volumePopup_->hide();
    QWidget::hideEvent(event);
}
