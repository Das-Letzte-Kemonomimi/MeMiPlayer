#pragma once

#include "settings/I18nManager.h"

#include <QDialog>
#include <QProcess>

class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;

namespace memi::ui {

class YouTubeSearchDialog final : public QDialog {
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(YouTubeSearchDialog)

  public:
    YouTubeSearchDialog(int initialMaxHeight, settings::I18nManager* i18n,
                        QWidget* parent = nullptr);

  signals:
    void mediaRequested(const QString& source, const QString& title, bool enqueue, int maxHeight);

  private:
    void search();
    void processSearchResults(int exitCode, QProcess::ExitStatus exitStatus);
    void requestSelectedMedia(bool enqueue);
    void showStatus(const QString& text, bool isError = false);

    settings::I18nManager* m_i18n = nullptr;
    QProcess m_process;
    QLineEdit* m_searchEdit = nullptr;
    QComboBox* m_qualityCombo = nullptr;
    QPushButton* m_searchButton = nullptr;
    QListWidget* m_resultsList = nullptr;
    QPushButton* m_playButton = nullptr;
    QPushButton* m_queueButton = nullptr;
    QLabel* m_statusLabel = nullptr;
};

} // namespace memi::ui
