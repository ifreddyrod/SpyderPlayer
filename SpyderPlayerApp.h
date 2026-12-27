#ifndef SPYDERPLAYERAPP_H
#define SPYDERPLAYERAPP_H

#include <functional>
#include <QWidget>
#include <memory> 
#include <QTimer>
#include <QMenu>
#include <QThread> 

#include "ui_PlayerMainWindow.h"
#include "AppData.h"
#include "SplashScreen.h"
#include "VideoControlPanel.h"
#include "VideoOverlay.h"
#include "PlaylistManager.h"
#include "VideoPlayer.h"
#include "QtPlayer.h"
#include "VLCPlayer.h"
//#include "FFmpegPlayer.h"
//#include "QtAV.h"
#include "ScreensaverInhibitor.h"
#include "SettingsManager.h"

using namespace std;

class SpyderPlayerApp : public QWidget
{
    Q_OBJECT

public:
    SpyderPlayerApp(QWidget *parent = nullptr, AppData *appData = nullptr);
    ~SpyderPlayerApp();

    void InitializePlayLists();
    void OnHSplitterResized(int, int);
    int GetVideoPanelWidth();
    int GetVideoPanelHeight();
    QWidget* GetVideoPanelWidget();
    int GetRetryTimeDelay();
    int GetMaxRetryCount();
    void ShowSplashScreenMsg(QString msg);
    void HideSplashScreenMsg(QString msg = "");
    AppData* GetAppData() { return appData_; }
    
private:
    QString version_ = "";
    string platform_ = "";
    bool isFullScreen_ = false; 
    bool isPlaylistVisible_ = true;
    bool isControlPanelVisible_ = true;
    bool isInitializing_ = false;
    bool mouseMoveActive_ = false;
    QPoint mousePressPos_;
    AppData *appData_;
    VideoPlayer* player_ = nullptr;
    QTimer *inactivityTimer_;
#if defined(Q_OS_WIN) || defined(Q_OS_MACOS)
    QTimer videoMouseTimer_;
    QPoint lastVideoMousePos_;
#endif
    QTimer *stalledVideoTimer_;
    QTimer *playbackStatusTimer_;
    class TrackMenu : public QMenu
    {
    public:
        QAction *addTrack(QString label, bool active);
    protected:
        void initStyleOption(QStyleOptionMenuItem *option, const QAction *action) const override;
    };
    TrackMenu audioTracksMenu_;
    bool audioTracksAvailable_ = false;
    void RefreshAudioTracks();
    void ShowAudioTracks();
    TrackMenu subtitlesMenu_;
    bool subtitlesEnabled_ = false;
    qint64 videoPosition_ = 0;
    qint64 videoDuration_ = 0;
    bool videoChangesPosition_ = false;
    bool isVideoPlaying_ = false;
    int volume_ = 100;
    bool retryPlaying_ = true;
    int retryCount_ = 3;
    string currentChannelName_ = "";
    string currentChannelSource_ = "";

    // Gui Forms
    Ui::PlayerMainWindow ui_;
    SplashScreen splashscreen_;
    VideoControlPanel controlpanel_;
    // Declare the parent first so its member child is destroyed before it.
    QWidget fullscreenOverlay_{this, Qt::Tool | Qt::FramelessWindowHint};
    VideoControlPanel controlpanelFS_;
    VideoOverlay* overlay_;
    PlaylistManager* playlistManager_;
    ScreensaverInhibitor* screensaverInhibitor_;
    SettingsManager* settingsManager_;


    // Event Overrides
    bool eventFilter(QObject *object, QEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void moveEvent(QMoveEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

    // GUI Functions
    void PlayerNormalScreen();
    void PlayerFullScreen();
    void PlayerMinimized();
    void ShowControlPanel();
    void HideFullscreenControls();
    void ToggleControlPanel();
    void TogglePlaylistView();
    void ChangePlayingUIStates(bool isPlaying);
    void PlaybackStateChanged(ENUM_PLAYER_STATE state);
    void PlayerDurationChanged(qint64 duration);
    void PlayerPositionChanged(qint64 position);
    void PlayerErrorOccured(const std::string& error);
    void ShowVideoResolution();
    void EnableSubtitles(bool enable);
    void ShowSubtitleTracks();
    void UserActivityDetected();
    void StalledVideoDetected();
    void ShowSettings();

    // Player Functions
    void RunPlaybackAction(std::function<void()> action);
    void StartSelectedChannel(string channelName, string source);
    void StopPlayerNow();
    void InitPlayer();
    void PlaySelectedChannel(string channelName, string source);
    void PlayPausePlayer();
    void StopPlayer();
    void MutePlayer();
    void SeekForward();
    void SeekBackward();
    void PlayNextChannel();
    void PlayPreviousChannel();
    void PlayLastChannel();
    void ToggleFullScreen();
    void ChangeVolume(int volume);
    void AdjustVolume(int delta);
    void UpdateVolumeSlider(int volume);
    void OnPositionSliderPressed();
    void OnPositionSliderMoved();
    void OnPositionSliderReleased();


    // Utility Functions
    void SearchChannels();
    void LoadSessionMedia(PlayListEntry entry);
    void LoadSessionPlaylist(PlayListEntry entry);
    void InactivityDetected();
    void UpdatePlaybackStatus();
    QString GetWindowStateString();
    void ShowCursorNormal();
    void ShowCursorBusy();
    void ShowCursorBlank();
    void JogPosition();
    
protected:
    void closeEvent(QCloseEvent *event) override;
};


#endif // SPYDERPLAYERAPP_H
