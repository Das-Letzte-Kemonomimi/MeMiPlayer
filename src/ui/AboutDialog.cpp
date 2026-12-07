#include "ui/AboutDialog.h"

#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

namespace memi::ui {

AboutDialog::AboutDialog(settings::I18nManager* i18n, QWidget* parent) : QDialog(parent) {
    setWindowTitle(i18n->trKey(QStringLiteral("dlg.about.title")));
    resize(460, 240);

    auto* root = new QVBoxLayout(this);
    auto* top = new QHBoxLayout();

    auto* logo = new QLabel(this);
    logo->setFixedSize(72, 72);
    logo->setPixmap(QIcon(QStringLiteral(":/icons/memiplayer.svg")).pixmap(72, 72));

    auto* infoCol = new QVBoxLayout();
    auto* titleLbl = new QLabel(
        QStringLiteral("<h2>MeMiPlayer %1</h2>").arg(QStringLiteral(MEMIPLAYER_VERSION_STR)), this);
    auto* descLbl = new QLabel(i18n->trKey(QStringLiteral("dlg.about.desc")), this);
    descLbl->setWordWrap(true);

    auto* stackLbl = new QLabel(
        QStringLiteral("C++20 • Qt %1 • libmpv / FFmpeg • DXVA2 / D3D11VA / VAAPI / VideoToolbox")
            .arg(QString::fromLatin1(qVersion())),
        this);
    stackLbl->setStyleSheet(QStringLiteral("color: #94a3b8; font-size: 11px;"));
    stackLbl->setWordWrap(true);

    infoCol->addWidget(titleLbl);
    infoCol->addWidget(descLbl);
    infoCol->addWidget(stackLbl);

    top->addWidget(logo, 0, Qt::AlignTop);
    top->addSpacing(12);
    top->addLayout(infoCol, 1);
    root->addLayout(top);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    buttons->button(QDialogButtonBox::Close)->setText(i18n->trKey(QStringLiteral("common.close")));
    root->addWidget(buttons);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::accept);
}

} // namespace memi::ui
