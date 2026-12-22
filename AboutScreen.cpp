#include "AboutScreen.h"
#include <QApplication>
#include <QVariant>
#include "SettingsManager.h"

//*****************************************************************************************
// About Screen Class
//*****************************************************************************************
AboutScreen::AboutScreen(SettingsManager* settingsManager)
{
    ui_.setupUi(this);

    settingsManager_ = settingsManager;

    // Display App Version
    ui_.Version_label->setText(QStringLiteral("Version: %1  (build %2, %3)")
        .arg(qApp->applicationVersion(), qApp->property("buildNumber").toString(),
             qApp->property("gitHash").toString()));
    ui_.Version_label->setToolTip(qApp->property("gitBranch").toString());
    ui_.Version_label->setTextInteractionFlags(Qt::TextSelectableByMouse);

    // Connect Slots
    connect(ui_.Back_button, &QPushButton::clicked, settingsManager_, &SettingsManager::ShowSettingsMainScreen);
}
