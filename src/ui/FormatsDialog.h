#pragma once

#include "engine/MpvPlayerEngine.h"
#include "settings/I18nManager.h"

#include <QDialog>
#include <QLineEdit>
#include <QListWidget>
#include <QTableWidget>

namespace memi::ui {

/**
 * @brief Displays every runtime decoder, demuxer, playlist, and protocol supported by
 * FFmpeg/libmpv.
 */
class FormatsDialog final : public QDialog {
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(FormatsDialog)

  public:
    FormatsDialog(const engine::MpvPlayerEngine* engine, settings::I18nManager* i18n,
                  QWidget* parent = nullptr);

  private:
    void applyFilter(const QString& query);

    QLineEdit* m_searchEdit = nullptr;
    QTableWidget* m_decodersTable = nullptr;
    QListWidget* m_demuxersList = nullptr;
};

} // namespace memi::ui
